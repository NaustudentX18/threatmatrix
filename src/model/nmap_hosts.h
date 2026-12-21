/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>
#include <vector>

// Pure parser for `nmap -sn -n <subnet>` text output. No LVGL, no process
// access.
namespace model {

struct NmapHost {
    std::string ip;
    std::string mac;
    std::string vendor;
};

// Parse nmap's stdout. Hosts appear in scan order, deduplicated by IP.
// Only entries whose address looks like IPv4 are kept.
std::vector<NmapHost> parse_nmap_ping(const std::string& output);

} // namespace model