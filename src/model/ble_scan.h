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
};

// Parse `btmgmt find` and bluetoothctl scan output together. Duplicate
// addresses are merged (prefer the non-empty name, keep the latest non-zero
// rssi); the result is sorted by address.
std::vector<BleDevice> parse_ble_scan(const std::string& output);

} // namespace model