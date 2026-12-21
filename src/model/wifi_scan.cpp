/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "wifi_scan.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <string_view>

namespace model {
namespace {

std::string_view strip(const std::string& line) {
    auto view = std::string_view(line);
    const auto first = view.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = view.find_last_not_of(" \t\r\n");
    return view.substr(first, last - first + 1);
}

std::string lower(std::string_view text) {
    std::string out(text);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

// Parse the leading number of a field like "2462" or "2462.0", ignoring any
// trailing text ("2462 MHz").
bool parse_number(const std::string& text, int32_t* out, bool allow_fraction) {
    char* end = nullptr;
    if (!allow_fraction) {
        const long value = std::strtol(text.c_str(), &end, 10);
        if (end != text.c_str()) {
            *out = static_cast<int32_t>(value);
            return true;
        }
    }
    end = nullptr;
    const double dbl = std::strtod(text.c_str(), &end);
    if (end != text.c_str()) {
        *out = static_cast<int32_t>(std::lround(dbl));
        return true;
    }
    return false;
}

bool is_mac_like(std::string_view text) {
    if (text.size() != 17) {
        return false;
    }
    for (size_t i = 0; i < text.size(); ++i) {
        if (i % 3 == 2) {
            if (text[i] != ':') {
                return false;
            }
        }
        else if (!std::isxdigit(static_cast<unsigned char>(text[i]))) {
            return false;
        }
    }
    return true;
}

std::string sanitize_ssid(const std::string& raw) {
    std::string out = raw;
    while (!out.empty() &&
           (out.back() == '\r' || out.back() == '\n' || out.back() == '\t' || out.back() == ' ')) {
        out.pop_back();
    }
    return out;
}

} // namespace

int channel_for_freq(int32_t freq_mhz) {
    if (freq_mhz >= 2412 && freq_mhz <= 2472) {
        return (freq_mhz - 2407) / 5;
    }
    if (freq_mhz == 2484) {
        return 14;
    }
    if (freq_mhz >= 5000 && freq_mhz <= 5900) {
        return (freq_mhz - 5000) / 5;
    }
    if (freq_mhz >= 5955) {
        return (freq_mhz - 5950) / 5;
    }
    return 0;
}

std::vector<ApInfo> parse_iw_scan(const std::string& output) {
    std::vector<ApInfo> result;
    ApInfo current;
    bool has_bss = false;
    bool seen_rsn = false;
    bool seen_wpa = false;
    bool seen_psk = false;
    bool seen_sae = false;
    bool privacy_in_caps = false;
    bool seen_signal = false;

    auto flush = [&]() {
        if (!has_bss) {
            return;
        }
        if (seen_rsn && seen_sae && seen_psk) {
            current.security = "WPA2/WPA3";
        }
        else if (seen_rsn && seen_sae) {
            current.security = "WPA3";
        }
        else if (seen_rsn) {
            current.security = "WPA2";
        }
        else if (seen_wpa) {
            current.security = "WPA";
        }
        else if (privacy_in_caps) {
            current.security = "WEP";
        }
        else {
            current.security = "Open";
        }
        result.push_back(current);
        current = ApInfo{};
        seen_rsn = false;
        seen_wpa = false;
        seen_psk = false;
        seen_sae = false;
        privacy_in_caps = false;
        seen_signal = false;
    };

    size_t pos = 0;
    while (pos <= output.size()) {
        const size_t newline = output.find('\n', pos);
        std::string line =
            (newline == std::string::npos) ? output.substr(pos) : output.substr(pos, newline - pos);
        const std::string_view trimmed = strip(line);
        const bool is_last = (newline == std::string::npos);

        if (trimmed.rfind("BSS ", 0) == 0) {
            const size_t paren = trimmed.find('(');
            std::string_view mac =
                (paren == std::string_view::npos) ? trimmed.substr(4) : trimmed.substr(4, paren - 4);
            while (!mac.empty() && std::isspace(static_cast<unsigned char>(mac.back()))) {
                mac.remove_suffix(1);
            }
            // Only "BSS aa:bb:cc:dd:ee:ff(...)" starts an AP block; lines like
            // "BSS Load:" are information elements inside the current block.
            if (is_mac_like(mac)) {
                flush();
                current.bssid = std::string(mac);
                has_bss = true;
            }
            if (is_last) {
                break;
            }
            pos = newline + 1;
            continue;
        }
        else if (has_bss) {
            if (trimmed.rfind("freq:", 0) == 0) {
                int32_t freq = 0;
                if (parse_number(std::string(trimmed.substr(5)), &freq, true)) {
                    current.freq_mhz = freq;
                    current.channel = channel_for_freq(freq);
                }
            }
            else if (trimmed.rfind("signal:", 0) == 0) {
                int32_t dbm = 0;
                if (parse_number(std::string(trimmed.substr(7)), &dbm, false)) {
                    current.signal_dbm = dbm;
                    seen_signal = true;
                }
            }
            else if (trimmed.rfind("capability:", 0) == 0) {
                if (lower(trimmed).find("privacy") != std::string::npos) {
                    privacy_in_caps = true;
                }
            }
            else if (trimmed.rfind("SSID:", 0) == 0) {
                // iw prints "SSID: <name>" (or "SSID: " for hidden). Strip the
                // single separator space; any further leading spaces belong to
                // the SSID and are preserved.
                std::string ssid = std::string(trimmed.substr(5));
                if (!ssid.empty() && ssid.front() == ' ') {
                    ssid.erase(0, 1);
                }
                current.ssid = sanitize_ssid(ssid);
            }
            else if (trimmed.rfind("RSN:", 0) == 0) {
                seen_rsn = true;
            }
            else if (trimmed.rfind("WPA:", 0) == 0) {
                seen_wpa = true;
            }
            else if (trimmed.rfind("Authentication suites:", 0) == 0 || trimmed.rfind("AKM:", 0) == 0) {
                const std::string suites = lower(trimmed);
                if (suites.find("sae") != std::string::npos) {
                    seen_sae = true;
                }
                if (suites.find("psk") != std::string::npos || suites.find("802.1x") != std::string::npos) {
                    seen_psk = true;
                }
            }
            else if (trimmed.rfind("WPS:", 0) == 0) {
                current.wps = true;
            }
        }

        if (is_last) {
            break;
        }
        pos = newline + 1;
    }
    flush();
    return result;
}

std::vector<EvilTwinFinding> detect_evil_twins(const std::vector<ApInfo>& aps) {
    std::vector<EvilTwinFinding> findings;
    for (const auto& candidate : aps) {
        if (candidate.ssid.empty() || candidate.security != "Open") {
            continue;
        }
        const ApInfo* secured = nullptr;
        for (const auto& other : aps) {
            if (other.bssid == candidate.bssid || other.ssid != candidate.ssid || other.security == "Open") {
                continue;
            }
            if (secured == nullptr || other.signal_dbm > secured->signal_dbm) {
                secured = &other;
            }
        }
        if (secured != nullptr) {
            findings.push_back(EvilTwinFinding{
                candidate.ssid, candidate.bssid, secured->bssid, candidate.signal_dbm, secured->signal_dbm});
        }
    }
    return findings;
}

} // namespace model