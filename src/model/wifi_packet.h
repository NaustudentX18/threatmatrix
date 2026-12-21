/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <string>

namespace model {

// One packet line produced by `tcpdump -i <mon> -nn -l -e` on a monitor
// interface. `valid` is false for tcpdump banner/summary lines.
struct WifiTcpdumpLine {
    bool valid{false};
    std::string sa;
    std::string bssid;
    std::string ssid;
    std::string summary;
    // Canonical frame description token from tcpdump ("Beacon", "Probe
    // Request", "DeAuthentication", "Data", "QoS Data", "ACK", ...). Empty
    // when the frame type could not be recognised.
    std::string subtype;
    int32_t rssi{0};
    int32_t channel{0};
    bool management{false};
    bool control{false};
    bool data{false};
    bool probe_request{false};
    bool deauth{false};
    bool disassoc{false};
};

WifiTcpdumpLine parse_tcpdump_80211_line(const std::string& line);

} // namespace model
