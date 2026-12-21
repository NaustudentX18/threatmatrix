/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "wifi_packet.h"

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

std::string mac_after(const std::string& line, const char* tag) {
    const std::size_t pos = line.find(tag);
    const std::size_t offset = std::strlen(tag);
    if (pos == std::string::npos || pos + offset + 17 > line.size()) {
        return {};
    }
    return line.substr(pos + offset, 17);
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
        while (num_begin > 0 &&
               (std::isdigit(static_cast<unsigned char>(line[num_begin - 1])) || line[num_begin - 1] == '-')) {
            --num_begin;
        }
        if (num_begin < begin) {
            packet.rssi = std::atoi(line.substr(num_begin, begin - num_begin).c_str());
        }
    }
    packet.sa = mac_after(line, " SA:");
    packet.bssid = mac_after(line, " BSSID:");
    const std::string lowered = lower(line);
    packet.probe_request = lowered.find("probe request") != std::string::npos;
    packet.deauth = lowered.find("deauth") != std::string::npos;
    packet.disassoc = lowered.find("disassoc") != std::string::npos;

    const std::size_t probe = line.find("Probe Request (");
    if (probe != std::string::npos) {
        const std::size_t begin = probe + 15;
        const std::size_t end = line.find(')', begin);
        if (end != std::string::npos) {
            packet.ssid = line.substr(begin, end - begin);
        }
    }

    if (lowered.find("data") != std::string::npos || lowered.find("qos") != std::string::npos ||
        lowered.find("null") != std::string::npos) {
        packet.data = true;
    }
    else if (packet.deauth || packet.disassoc || packet.probe_request ||
             lowered.find("beacon") != std::string::npos || lowered.find("probe") != std::string::npos ||
             lowered.find("auth") != std::string::npos || lowered.find("assoc") != std::string::npos ||
             lowered.find("action") != std::string::npos) {
        packet.management = true;
    }
    else {
        packet.control = true;
    }
    return packet;
}

} // namespace model
