/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Pure parser for airodump-ng capture files ("airodump-ng -w out --csv
// capture"). No LVGL, no file access.
namespace model {

struct AirodumpAp {
    std::string bssid;
    std::string ssid;
    std::string privacy;
    std::string cipher;
    std::string auth;
    int32_t channel{0};
    int32_t power{0};
};

struct AirodumpStation {
    std::string mac;
    std::string bssid;
    std::string probe;
    int32_t power{0};
    int32_t packets{0};
};

struct AirodumpSnapshot {
    std::vector<AirodumpAp> access_points;
    std::vector<AirodumpStation> stations;
};

// Parse an airodump-ng CSV capture. Sections are delimited by their header
// lines; malformed rows are skipped.
AirodumpSnapshot parse_airodump_csv(const std::string& csv);

} // namespace model