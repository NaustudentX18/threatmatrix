/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Pure parser for `iw dev <if> scan` output. No LVGL, no device access.
namespace model {

struct ApInfo {
    std::string bssid;
    std::string ssid;
    int32_t freq_mhz{0};
    int32_t channel{0};
    int32_t signal_dbm{0};
    std::string security; // "Open","WEP","WPA","WPA2","WPA3","WPA2/WPA3" etc
    bool wps{false};
};

// Wi-Fi channel number for a frequency in MHz; 0 when the frequency maps to
// no known channel (e.g. 2411, 2473, 4900, or out of any band).
int channel_for_freq(int32_t freq_mhz);

// Parse the full stdout of `iw dev <if> scan`. Blocks are keyed by their
// "BSS <mac>(...)" line; blocks without one are skipped.
std::vector<ApInfo> parse_iw_scan(const std::string& output);

} // namespace model