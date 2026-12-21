/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "ble_scan.h"

#include "ble_advert.h"

#include <cctype>
#include <cstdlib>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace model {
namespace {

// Split a line into whitespace-delimited tokens.
std::vector<std::string_view> split_tokens(const std::string_view line) {
    std::vector<std::string_view> tokens;
    size_t pos = 0;
    while (pos < line.size()) {
        const size_t start = line.find_first_not_of(" \t\r", pos);
        if (start == std::string_view::npos) {
            break;
        }
        const size_t end = line.find_first_of(" \t\r", start + 1);
        const size_t stop = (end == std::string_view::npos) ? line.size() : end;
        tokens.push_back(line.substr(start, stop - start));
        pos = stop;
    }
    return tokens;
}

std::string json_string(const std::string& line, const char* key) {
    const std::string needle = std::string("\"") + key + "\":\"";
    const std::size_t start = line.find(needle);
    if (start == std::string::npos) {
        return {};
    }
    std::size_t pos = start + needle.size();
    std::string out;
    while (pos < line.size()) {
        const char ch = line[pos++];
        if (ch == '\\' && pos < line.size()) {
            const char escaped = line[pos++];
            if (escaped == 'n') {
                out += '\n';
            }
            else if (escaped == 't') {
                out += '\t';
            }
            else {
                out += escaped;
            }
        }
        else if (ch == '"') {
            break;
        }
        else {
            out += ch;
        }
    }
    return out;
}

int32_t json_int(const std::string& line, const char* key, int32_t fallback = 0) {
    const std::string needle = std::string("\"") + key + "\":";
    const std::size_t start = line.find(needle);
    if (start == std::string::npos) {
        return fallback;
    }
    const char* begin = line.c_str() + start + needle.size();
    char* end = nullptr;
    const long value = std::strtol(begin, &end, 10);
    if (end == begin) {
        return fallback;
    }
    return static_cast<int32_t>(value);
}

bool is_mac(const std::string& text) {
    if (text.size() != 17) {
        return false;
    }
    int colons = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (i % 3 == 2) {
            if (c != ':') {
                return false;
            }
            ++colons;
        }
        else if (!std::isxdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    return colons == 5;
}

} // namespace

std::vector<BleDevice> parse_ble_scan(const std::string& output) {
    // Merged by address so duplicates collapse into one entry.
    std::map<std::string, BleDevice> merged;

    size_t pos = 0;
    while (pos <= output.size()) {
        const size_t newline = output.find('\n', pos);
        std::string line =
            (newline == std::string::npos) ? output.substr(pos) : output.substr(pos, newline - pos);
        const bool is_last = (newline == std::string::npos);
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }

        // Structured helper line: TM_BLE {"address":"...","name":"...",...}
        if (line.rfind("TM_BLE ", 0) == 0) {
            const std::string json = line.substr(7);
            const std::string mac = json_string(json, "address");
            if (is_mac(mac)) {
                BleDevice& device = merged[mac];
                device.address = mac;
                const std::string name = json_string(json, "name");
                if (!name.empty()) {
                    device.name = name;
                }
                const std::string type = json_string(json, "address_type");
                if (!type.empty()) {
                    device.address_type = type;
                }
                const int32_t rssi = json_int(json, "rssi", 0);
                if (rssi != 0) {
                    device.rssi = rssi;
                }
                const std::string advert = json_string(json, "adv_hex");
                if (!advert.empty()) {
                    device.advert_hex = advert;
                    const BleAdvertInfo info = parse_ble_advert_hex(advert);
                    if (info.valid) {
                        device.beacon_type = info.beacon_type;
                        device.tracker = info.tracker;
                        if (device.name.empty() && !info.local_name.empty()) {
                            device.name = info.local_name;
                        }
                    }
                }
            }
        }
        // btmgmt: "hci0 dev_found: AA:BB:CC:DD:EE:FF type LE Public rssi -62 ..."
        //         possibly with a trailing "name <free text>" tail.
        const size_t dev_found = line.find("dev_found:");
        if (dev_found != std::string::npos) {
            const std::vector<std::string_view> tokens =
                split_tokens(std::string_view(line).substr(dev_found + 10));
            // Expect: <mac> type <type...> rssi <n> [name <free...>]
            for (size_t i = 0; i < tokens.size(); ++i) {
                if (tokens[i] == "type" && i + 1 < tokens.size()) {
                    std::string type(tokens[i + 1]);
                    // Address types may be multi-word ("LE Public", "BR/EDR").
                    if (i + 2 < tokens.size() && (tokens[i + 2] == "Public" || tokens[i + 2] == "Random" ||
                                                  tokens[i + 2] == "LE" || tokens[i + 2] == "BR/EDR")) {
                        type += " ";
                        type += std::string(tokens[i + 2]);
                        i += 2;
                    }
                    const std::string mac(tokens[0]);
                    if (is_mac(mac)) {
                        BleDevice& device = merged[mac];
                        device.address = mac;
                        device.address_type = type;
                    }
                }
                else if (tokens[i] == "rssi" && i + 1 < tokens.size()) {
                    const std::string token(tokens[i + 1]);
                    char* end = nullptr;
                    const long rssi = std::strtol(token.c_str(), &end, 10);
                    if (end != token.c_str()) {
                        const std::string mac(tokens[0]);
                        if (is_mac(mac)) {
                            BleDevice& device = merged[mac];
                            device.address = mac;
                            // Keep the latest non-zero rssi.
                            if (rssi != 0) {
                                device.rssi = static_cast<int32_t>(rssi);
                            }
                        }
                    }
                }
                else if (tokens[i] == "name") {
                    // Join remaining tokens after "name".
                    std::string name;
                    for (size_t j = i + 1; j < tokens.size(); ++j) {
                        if (!name.empty()) {
                            name += " ";
                        }
                        name += std::string(tokens[j]);
                    }
                    const std::string mac(tokens[0]);
                    if (is_mac(mac) && !name.empty()) {
                        BleDevice& device = merged[mac];
                        device.address = mac;
                        if (device.name.empty()) {
                            device.name = name;
                        }
                    }
                    break;
                }
            }
        }
        else {
            // bluetoothctl: "Device AA:BB:CC:DD:EE:FF Some Name" (name may be
            // empty or "(public)"; no rssi).
            const std::vector<std::string_view> tokens = split_tokens(line);
            if (tokens.size() >= 2 && tokens[0] == "Device" && is_mac(std::string(tokens[1]))) {
                const std::string mac(tokens[1]);
                BleDevice& device = merged[mac];
                device.address = mac;
                if (tokens.size() >= 3) {
                    std::string name(tokens[2]);
                    if (name != "(public)" && name != "(unknown)") {
                        device.name = name;
                    }
                }
            }
        }

        if (is_last) {
            break;
        }
        pos = newline + 1;
    }

    std::vector<BleDevice> result;
    result.reserve(merged.size());
    for (auto& entry : merged) {
        result.push_back(entry.second);
    }
    return result;
}

} // namespace model