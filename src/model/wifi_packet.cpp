/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "wifi_packet.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace model {
namespace {

std::string lower(std::string value) {
    for (auto& ch : value) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return value;
}

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

int32_t freq_to_channel(int32_t freq) {
    if (freq >= 2412 && freq <= 2472) {
        return (freq - 2407) / 5;
    }
    if (freq == 2484) {
        return 14;
    }
    if (freq >= 5000 && freq <= 5900) {
        return (freq - 5000) / 5;
    }
    if (freq >= 5955 && freq <= 7115) {
        return (freq - 5950) / 5;
    }
    return 0;
}

bool looks_like_mac(const std::string& line, std::size_t offset) {
    if (offset + 17 > line.size()) {
        return false;
    }
    for (std::size_t i = 0; i < 17; ++i) {
        const char c = line[offset + i];
        if (i % 3 == 2) {
            if (c != ':') {
                return false;
            }
        }
        else if (!std::isxdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return true;
}

std::string mac_after(const std::string& line, const char* tag) {
    const std::size_t pos = line.find(tag);
    const std::size_t offset = std::strlen(tag);
    if (pos == std::string::npos || !looks_like_mac(line, pos + offset)) {
        return {};
    }
    return line.substr(pos + offset, 17);
}

enum class FrameKind {
    Management,
    Control,
    Data,
};

struct FramePattern {
    const char* text;
    FrameKind kind;
    const char* canonical;
};

// Longest phrases first so "QoS Data" never matches "Data" and "Block Ack
// Request" never matches "Block Ack". Matching is done on the token after the
// address fields, never against the whole line (an SSID such as "Public Auth
// Data" must not change how a Beacon is classified).
const FramePattern kFramePatterns[] = {
    {"Reassociation Response", FrameKind::Management, "Reassociation Response"},
    {"Reassociation Request", FrameKind::Management, "Reassociation Request"},
    {"Timing Advertisement", FrameKind::Management, "Timing Advertisement"},
    {"Association Response", FrameKind::Management, "Association Response"},
    {"Association Request", FrameKind::Management, "Association Request"},
    {"DeAuthentication", FrameKind::Management, "DeAuth"},
    {"Deauthentication", FrameKind::Management, "DeAuth"},
    {"Disassociation", FrameKind::Management, "Disassoc"},
    {"Disassoc", FrameKind::Management, "Disassoc"},
    {"Probe Request", FrameKind::Management, "Probe Request"},
    {"Probe Response", FrameKind::Management, "Probe Response"},
    {"Authentication", FrameKind::Management, "Authentication"},
    {"Action", FrameKind::Management, "Action"},
    {"Beacon", FrameKind::Management, "Beacon"},
    {"ATIM", FrameKind::Management, "ATIM"},
    {"Measurement", FrameKind::Management, "Measurement"},
    {"Block Ack Request", FrameKind::Control, "Block Ack Request"},
    {"Block Ack", FrameKind::Control, "Block Ack"},
    {"VHT NDP Announcement", FrameKind::Control, "VHT NDP Announcement"},
    {"Control Wrapper", FrameKind::Control, "Control Wrapper"},
    {"CF-End+CF-Ack", FrameKind::Control, "CF-End+CF-Ack"},
    {"CF-End", FrameKind::Control, "CF-End"},
    {"PS-Poll", FrameKind::Control, "PS-Poll"},
    {"Trigger", FrameKind::Control, "Trigger"},
    {"BAR", FrameKind::Control, "Block Ack Request"},
    {"RTS", FrameKind::Control, "RTS"},
    {"CTS", FrameKind::Control, "CTS"},
    {"ACK", FrameKind::Control, "ACK"},
    {"BA", FrameKind::Control, "Block Ack"},
    {"QoS Data CF-Ack+CF-Poll", FrameKind::Data, "QoS Data"},
    {"QoS Data CF-Ack", FrameKind::Data, "QoS Data"},
    {"QoS Data CF-Poll", FrameKind::Data, "QoS Data"},
    {"QoS Data", FrameKind::Data, "QoS Data"},
    {"QoS Null", FrameKind::Data, "QoS Null"},
    {"QoS CF-Ack+CF-Poll", FrameKind::Data, "QoS Data"},
    {"QoS CF-Ack", FrameKind::Data, "QoS Data"},
    {"QoS CF-Poll", FrameKind::Data, "QoS Data"},
    {"Null function", FrameKind::Data, "Null"},
    {"Data CF-Ack+CF-Poll", FrameKind::Data, "Data"},
    {"Data CF-Ack", FrameKind::Data, "Data"},
    {"Data CF-Poll", FrameKind::Data, "Data"},
    {"Data", FrameKind::Data, "Data"},
    {"Null", FrameKind::Data, "Null"},
};

bool matches_at(const std::string& lowered, const char* token) {
    const std::string text(token);
    if (lowered.size() < text.size()) {
        return false;
    }
    if (lowered.compare(0, text.size(), lower(text)) != 0) {
        return false;
    }
    if (lowered.size() == text.size()) {
        return true;
    }
    const char next = lowered[text.size()];
    return next == ' ' || next == '(' || next == ',' || next == ':' || next == ']';
}

// Offset of the first character after the last frame address field.
std::size_t frame_description_offset(const std::string& line) {
    static const char* const kTags[] = {"BSSID:", "SA:", "DA:", "RA:", "TA:"};
    std::size_t end = 0;
    for (const char* tag : kTags) {
        std::size_t search = 0;
        while (true) {
            const std::size_t pos = line.find(tag, search);
            if (pos == std::string::npos) {
                break;
            }
            const bool preceded_by_space = pos > 0 && line[pos - 1] == ' ';
            const std::size_t address_start = pos + std::strlen(tag);
            if (preceded_by_space && looks_like_mac(line, address_start)) {
                end = std::max(end, address_start + 17);
            }
            search = pos + 1;
        }
    }
    return end;
}

std::string extract_parenthesized(const std::string& text) {
    const std::size_t open = text.find('(');
    if (open == std::string::npos) {
        return {};
    }
    const std::size_t close = text.find(')', open + 1);
    if (close == std::string::npos) {
        return {};
    }
    return text.substr(open + 1, close - open - 1);
}

} // namespace

WifiTcpdumpLine parse_tcpdump_80211_line(const std::string& line) {
    WifiTcpdumpLine packet;
    if (line.size() < 24 || !std::isdigit(static_cast<unsigned char>(line[0]))) {
        return packet;
    }
    const std::size_t mhz = line.find(" MHz");
    const std::size_t dbm = line.find("dBm signal");
    if (mhz == std::string::npos && dbm == std::string::npos) {
        return packet;
    }
    packet.valid = true;

    if (mhz != std::string::npos) {
        const std::size_t start = line.rfind(' ', mhz - 1);
        if (start != std::string::npos && start + 1 < mhz) {
            const std::string token = line.substr(start + 1, mhz - start - 1);
            const int32_t freq = std::atoi(token.c_str());
            packet.channel = freq_to_channel(freq);
        }
    }
    if (dbm != std::string::npos) {
        std::size_t begin = dbm;
        // Skip optional spaces immediately before "dBm".
        while (begin > 0 && line[begin - 1] == ' ') {
            --begin;
        }
        std::size_t num_begin = begin;
        while (num_begin > 0 && (std::isdigit(static_cast<unsigned char>(line[num_begin - 1])) ||
                                 line[num_begin - 1] == '-')) {
            --num_begin;
        }
        if (num_begin < begin) {
            packet.rssi = std::atoi(line.substr(num_begin, begin - num_begin).c_str());
        }
    }
    packet.sa = mac_after(line, " SA:");
    if (packet.sa.empty()) {
        packet.sa = mac_after(line, " TA:");
    }
    packet.bssid = mac_after(line, " BSSID:");

    const std::size_t description_start = frame_description_offset(line);
    const std::string remainder = trim(line.substr(description_start));
    const std::string lowered_remainder = lower(remainder);

    bool matched = false;
    for (const auto& pattern : kFramePatterns) {
        if (!matches_at(lowered_remainder, pattern.text)) {
            continue;
        }
        packet.subtype = pattern.canonical;
        switch (pattern.kind) {
        case FrameKind::Management:
            packet.management = true;
            break;
        case FrameKind::Control:
            packet.control = true;
            break;
        case FrameKind::Data:
            packet.data = true;
            break;
        }
        matched = true;
        break;
    }

    if (!matched) {
        // Be conservative for an unrecognised frame description: classify
        // only the token before any '(' so SSIDs cannot inject keywords.
        const std::string head = lower(remainder.substr(0, remainder.find('(')));
        if (head.find("beacon") != std::string::npos || head.find("probe") != std::string::npos ||
            head.find("auth") != std::string::npos || head.find("assoc") != std::string::npos ||
            head.find("action") != std::string::npos) {
            packet.management = true;
        }
        else if (head.find("data") != std::string::npos || head.find("qos") != std::string::npos ||
                 head.find("null") != std::string::npos) {
            packet.data = true;
        }
        else {
            packet.control = true;
        }
    }

    packet.probe_request = packet.subtype == "Probe Request";
    packet.deauth = packet.subtype == "DeAuth";
    packet.disassoc = packet.subtype == "Disassoc";

    if (packet.subtype == "Probe Request" || packet.subtype == "Probe Response" ||
        packet.subtype == "Beacon") {
        packet.ssid = extract_parenthesized(remainder);
    }
    return packet;
}

} // namespace model
