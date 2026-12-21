/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Pure parsers for Bluetooth discovery output. No LVGL, no device access.
namespace model {

struct BleDevice {
    std::string address;
    std::string name;
    std::string address_type; // e.g. "LE Public", "LE Random", "BR/EDR Public"
    int32_t rssi{0};
    std::string advert_hex;  // raw AD structures (hex), empty when unavailable
    std::string beacon_type; // iBeacon / Eddystone-* / AirTag/FindMy / ...
    bool tracker{false};
};

// Parse `btmgmt find`, bluetoothctl scan and TM_BLE JSON-line output together.
// Duplicate addresses are merged (prefer the non-empty name, keep the latest
// non-zero rssi); the result is sorted by address. TM_BLE advert hex is
// decoded with the BLE advert parser for beacon/tracker classification.
std::vector<BleDevice> parse_ble_scan(const std::string& output);

} // namespace model