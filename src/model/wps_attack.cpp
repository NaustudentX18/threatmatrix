/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "wps_attack.h"

#include "wifi_scan.h"

#include <algorithm>
#include <cctype>
#include <string_view>

namespace model {
namespace {

std::string_view trimmed(std::string_view view) {
    const auto first = view.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = view.find_last_not_of(" \t\r\n");
    return view.substr(first, last - first + 1);
}

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

} // namespace

bool ap_has_wps(const std::string& block) {
    std::string_view view(block);
    size_t pos = 0;
    while (pos <= view.size()) {
        const size_t newline = view.find('\n', pos);
        const std::string_view line =
            trimmed(newline == std::string_view::npos ? view.substr(pos) : view.substr(pos, newline - pos));
        const std::string lowered = lower(std::string(line));
        if (lowered.rfind("wps:", 0) == 0 || lowered.find("wps") != std::string::npos) {
            return true;
        }
        if (newline == std::string_view::npos) {
            break;
        }
        pos = newline + 1;
    }
    return false;
}

std::vector<WpsTarget> wps_targets_from_scan(const std::string& scan_output) {
    std::vector<WpsTarget> targets;
    std::string_view view(scan_output);
    size_t pos = 0;
    std::string block;
    while (pos <= view.size()) {
        const size_t newline = view.find('\n', pos);
        const std::string_view line =
            trimmed(newline == std::string_view::npos ? view.substr(pos) : view.substr(pos, newline - pos));
        if (line.rfind("BSS ", 0) == 0 && !block.empty()) {
            // Flush the previous block below.
            if (ap_has_wps(block)) {
                WpsTarget target;
                const size_t open = block.find('(');
                const size_t close = block.rfind(')');
                if (open != std::string::npos && close != std::string::npos && close > open + 1) {
                    target.bssid = block.substr(open + 1, close - open - 1);
                }
                // Extract signal and freq from the block.
                size_t block_pos = 0;
                while (block_pos <= block.size()) {
                    const size_t block_newline = block.find('\n', block_pos);
                    const std::string_view block_line = trimmed(block_newline == std::string::npos
                                                                     ? std::string_view(block).substr(block_pos)
                                                                     : std::string_view(block).substr(block_pos, block_newline - block_pos));
                    if (block_line.rfind("signal:", 0) == 0) {
                        std::string_view value = block_line.substr(7);
                        value = trimmed(value);
                        const size_t space = value.find(' ');
                        if (space != std::string_view::npos) {
                            value = value.substr(0, space);
                        }
                        target.signal_dbm = static_cast<int32_t>(std::atoi(std::string(value).c_str()));
                    }
                    if (block_line.rfind("freq:", 0) == 0) {
                        const std::string_view value = trimmed(block_line.substr(5));
                        target.channel = channel_for_freq(static_cast<int32_t>(std::atoi(std::string(value).c_str())));
                    }
                    if (block_newline == std::string::npos) {
                        break;
                    }
                    block_pos = block_newline + 1;
                }
                if (!target.bssid.empty()) {
                    targets.push_back(target);
                }
            }
            block.clear();
        }
        if (!block.empty()) {
            block += "\n";
        }
        block += std::string(line);
        if (newline == std::string_view::npos) {
            break;
        }
        pos = newline + 1;
    }
    if (!block.empty() && ap_has_wps(block)) {
        WpsTarget target;
        const size_t open = block.find('(');
        const size_t close = block.rfind(')');
        if (open != std::string::npos && close != std::string::npos && close > open + 1) {
            target.bssid = block.substr(open + 1, close - open - 1);
        }
        size_t block_pos = 0;
        while (block_pos <= block.size()) {
            const size_t block_newline = block.find('\n', block_pos);
            const std::string_view block_line = trimmed(block_newline == std::string::npos
                                                             ? std::string_view(block).substr(block_pos)
                                                             : std::string_view(block).substr(block_pos, block_newline - block_pos));
            if (block_line.rfind("signal:", 0) == 0) {
                std::string_view value = trimmed(block_line.substr(7));
                const size_t space = value.find(' ');
                if (space != std::string_view::npos) {
                    value = value.substr(0, space);
                }
                target.signal_dbm = static_cast<int32_t>(std::atoi(std::string(value).c_str()));
            }
            if (block_line.rfind("freq:", 0) == 0) {
                const std::string_view value = trimmed(block_line.substr(5));
                target.channel = channel_for_freq(static_cast<int32_t>(std::atoi(std::string(value).c_str())));
            }
            if (block_newline == std::string::npos) {
                break;
            }
            block_pos = block_newline + 1;
        }
        if (!target.bssid.empty()) {
            targets.push_back(target);
        }
    }
    std::stable_sort(targets.begin(), targets.end(), [](const WpsTarget& a, const WpsTarget& b) {
        return a.signal_dbm > b.signal_dbm;
    });
    return targets;
}

WpsResult parse_reaver_output(const std::string& output) {
    WpsResult result;
    std::string_view view(output);
    size_t pos = 0;
    auto parse_quoted = [](std::string_view line, const char* marker) {
        const size_t at = line.find(marker);
        if (at == std::string_view::npos) {
            return std::string{};
        }
        std::string_view rest = trimmed(line.substr(at + std::char_traits<char>::length(marker)));
        if (rest.size() >= 2 && rest.front() == '\'' && rest.back() == '\'') {
            return std::string(rest.substr(1, rest.size() - 2));
        }
        return std::string{};
    };
    while (pos <= view.size()) {
        const size_t newline = view.find('\n', pos);
        const std::string_view line =
            trimmed(newline == std::string_view::npos ? view.substr(pos) : view.substr(pos, newline - pos));
        const std::string lowered = lower(std::string(line));
        if (lowered.find("wps transaction succeeded") != std::string::npos ||
            lowered.find("wps pin succeeded") != std::string::npos) {
            result.pin_found = true;
        }
        // Reaver prints the recovered PIN and PSK on their own lines, often
        // after the success banner:
        //   [+] WPS PIN: '12345670'
        //   [+] WPS PSK: 'somepassphrase'
        if (lowered.find("wps pin:") != std::string::npos) {
            const std::string pin = parse_quoted(std::string(line), "WPS PIN:");
            if (!pin.empty()) {
                result.pin = pin;
                result.pin_found = true;
            }
        }
        if (lowered.find("wps psk:") != std::string::npos) {
            const std::string psk = parse_quoted(std::string(line), "WPS PSK:");
            if (!psk.empty()) {
                result.psk = psk;
                result.pin_found = true;
            }
        }
        if (newline == std::string_view::npos) {
            break;
        }
        pos = newline + 1;
    }
    return result;
}

} // namespace model
