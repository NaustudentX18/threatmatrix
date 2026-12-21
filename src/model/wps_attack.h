/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Pure parsing of `reaver -c <chan> -b <bssid> -vv -N -T 5 -d 2` output and
// WPS AP selection from an `iw dev <if> scan` listing. No LVGL, no device
// access, unit-tested.
namespace model {

struct WpsTarget {
    std::string bssid;
    std::string ssid;
    int32_t channel{0};
    int32_t signal_dbm{0};
};

// True when an AP block carries WPS (a "WPS:" or "WPS *" capability line).
bool ap_has_wps(const std::string& block);

// Scan-output blocks that advertise WPS, best signal first.
std::vector<WpsTarget> wps_targets_from_scan(const std::string& scan_output);

// Reaver progress parsed from its -vv output: the "WPS transaction
// succeeded"/"WPS PIN succeeded" lines carry the recovered PIN and the PSK.
// Returns empty strings when reaver is still working or found nothing.
struct WpsResult {
    bool pin_found{false};
    std::string pin;
    std::string psk;
};
WpsResult parse_reaver_output(const std::string& output);

} // namespace model
