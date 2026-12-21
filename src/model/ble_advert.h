/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace model {

// Decoded BLE advertising data (AD structures). Pure parser: no BlueZ, no
// device access. `valid` is true when at least one well-formed AD structure
// was parsed.
struct BleAdvertInfo {
    bool valid{false};
    std::string local_name;
    int tx_power{0};
    bool has_tx_power{false};
    std::vector<std::string> service_uuids;
    std::vector<std::string> manufacturer_ids;
    // Beacon/device family recognised from the advertisement: "iBeacon",
    // "Eddystone-UID", "Eddystone-URL", "Eddystone-TLM", "Eddystone-EID",
    // "AirTag/FindMy", "Fast Pair", "Swift Pair", "Apple ...", "Samsung ...".
    std::string beacon_type;
    std::string detail;
    bool tracker{false};
};

// Parses a hex-encoded advertisement (spaces/colons/commas allowed).
BleAdvertInfo parse_ble_advert_hex(const std::string& hex);

} // namespace model
