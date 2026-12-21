/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "ble_advert.h"

#include <algorithm>
#include <cctype>
#include <cstdio>

namespace model {
namespace {

int hex_digit(char ch) {
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return ch - 'a' + 10;
    }
    if (ch >= 'A' && ch <= 'F') {
        return ch - 'A' + 10;
    }
    return -1;
}

std::vector<uint8_t> parse_hex_bytes(const std::string& hex) {
    std::vector<uint8_t> bytes;
    int high = -1;
    for (std::size_t i = 0; i < hex.size(); ++i) {
        const char ch = hex[i];
        if (std::isxdigit(static_cast<unsigned char>(ch))) {
            const int value = hex_digit(ch);
            if (high < 0) {
                high = value;
            }
            else {
                bytes.push_back(static_cast<uint8_t>((high << 4) | value));
                high = -1;
            }
        }
        else if ((ch == 'x' || ch == 'X') && high == 0 && i > 0 && hex[i - 1] == '0') {
            high = -1; // ignore a "0x" prefix
        }
        else if (ch == ' ' || ch == ':' || ch == ',' || ch == '-' || ch == '\t' || ch == '\n' || ch == '\r') {
            if (high >= 0) {
                return {};
            }
        }
        else {
            return {};
        }
    }
    if (high >= 0) {
        return {};
    }
    return bytes;
}

std::string hex_byte(uint8_t value) {
    char buffer[8]{};
    std::snprintf(buffer, sizeof(buffer), "%02x", value);
    return buffer;
}

std::string uuid16(uint16_t value) {
    char buffer[16]{};
    std::snprintf(buffer, sizeof(buffer), "0x%04X", value);
    return buffer;
}

std::string uuid128(const uint8_t* bytes) {
    // Bluetooth UUIDs are transmitted little-endian.
    uint8_t ordered[16]{};
    for (int i = 0; i < 16; ++i) {
        ordered[i] = bytes[15 - i];
    }
    std::string out;
    for (int i = 0; i < 16; ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) {
            out += '-';
        }
        out += hex_byte(ordered[i]);
    }
    return out;
}

std::string printable_name(const std::vector<uint8_t>& data) {
    std::string name;
    for (uint8_t byte : data) {
        if (byte >= 0x20 && byte < 0x7f) {
            name += static_cast<char>(byte);
        }
    }
    return name;
}

std::string decode_eddystone_url(const std::vector<uint8_t>& payload) {
    if (payload.empty()) {
        return {};
    }
    // Eddystone-URL scheme prefixes.
    static const char* const kSchemes[] = {"http://www.", "https://www.", "http://", "https://"};
    // URL expansion table: 0 = end, 1..13 = a..m, 14..26 = n..z (second
    // nibble table) is handled by the 27-entry standard table below.
    static const char kChars[] = "abcdefghijklmnopqrstuvwxyz";
    std::string url;
    if (payload[0] < 4) {
        url += kSchemes[payload[0]];
    }
    for (std::size_t i = 1; i < payload.size(); ++i) {
        const uint8_t byte = payload[i];
        const uint8_t high = static_cast<uint8_t>(byte >> 4);
        const uint8_t low = static_cast<uint8_t>(byte & 0x0f);
        auto append_code = [&](uint8_t code) {
            if (code >= 1 && code <= 26) {
                url += kChars[code - 1];
            }
            else {
                switch (code) {
                case 0:
                    break;
                case 27:
                    url += '-';
                    break;
                case 28:
                    url += '.';
                    break;
                case 29:
                    url += '/';
                    break;
                default:
                    break;
                }
            }
        };
        append_code(high);
        append_code(low);
    }
    return url;
}

void add_unique(std::vector<std::string>& list, const std::string& value) {
    if (!value.empty() && std::find(list.begin(), list.end(), value) == list.end()) {
        list.push_back(value);
    }
}

bool contains_uuid(const std::vector<std::string>& uuids, const char* value) {
    return std::find(uuids.begin(), uuids.end(), std::string(value)) != uuids.end();
}

} // namespace

BleAdvertInfo parse_ble_advert_hex(const std::string& hex) {
    BleAdvertInfo info;
    const std::vector<uint8_t> bytes = parse_hex_bytes(hex);
    if (bytes.empty()) {
        return info;
    }

    std::size_t pos = 0;
    while (pos < bytes.size()) {
        const uint8_t length = bytes[pos++];
        if (length == 0) {
            break; // zero padding to end of PDU
        }
        if (pos + length > bytes.size()) {
            break;
        }
        const uint8_t type = bytes[pos++];
        const std::size_t payload_len = length - 1;
        const uint8_t* payload = bytes.data() + pos;
        pos += payload_len;
        info.valid = true;

        if (type == 0x08 || type == 0x09) {
            const std::string name = printable_name(std::vector<uint8_t>(payload, payload + payload_len));
            if (!name.empty()) {
                info.local_name = name;
            }
        }
        else if (type == 0x0a && payload_len >= 1) {
            info.tx_power = static_cast<int8_t>(payload[0]);
            info.has_tx_power = true;
        }
        else if (type == 0x02 || type == 0x03) {
            for (std::size_t i = 0; i + 1 < payload_len; i += 2) {
                const uint16_t uuid =
                    static_cast<uint16_t>(payload[i]) | (static_cast<uint16_t>(payload[i + 1]) << 8);
                add_unique(info.service_uuids, uuid16(uuid));
            }
        }
        else if (type == 0x06 || type == 0x07) {
            for (std::size_t i = 0; i + 15 < payload_len; i += 16) {
                add_unique(info.service_uuids, uuid128(payload + i));
            }
        }
        else if (type == 0x16 && payload_len >= 2) {
            const uint16_t uuid =
                static_cast<uint16_t>(payload[0]) | (static_cast<uint16_t>(payload[1]) << 8);
            add_unique(info.service_uuids, uuid16(uuid));
            const std::vector<uint8_t> service_data(payload + 2, payload + payload_len);
            if (uuid == 0xfeaa && !service_data.empty()) {
                const uint8_t frame = service_data[0];
                if (frame == 0x00) {
                    info.beacon_type = "Eddystone-UID";
                }
                else if (frame == 0x10) {
                    info.beacon_type = "Eddystone-URL";
                    const std::vector<uint8_t> url_data(service_data.begin() + 1, service_data.end());
                    info.detail = "Eddystone URL: " + decode_eddystone_url(url_data);
                }
                else if (frame == 0x20) {
                    info.beacon_type = "Eddystone-TLM";
                }
                else if (frame == 0x30) {
                    info.beacon_type = "Eddystone-EID";
                }
                else {
                    info.beacon_type = "Eddystone";
                }
            }
            else if (uuid == 0xfe2c) {
                info.beacon_type = "Fast Pair";
                if (service_data.size() >= 3) {
                    char model[32]{};
                    std::snprintf(model,
                                  sizeof(model),
                                  "Fast Pair model 0x%02x%02x%02x",
                                  service_data[0],
                                  service_data[1],
                                  service_data[2]);
                    info.detail = model;
                }
            }
        }
        else if (type == 0xff && payload_len >= 2) {
            const uint16_t company =
                static_cast<uint16_t>(payload[0]) | (static_cast<uint16_t>(payload[1]) << 8);
            add_unique(info.manufacturer_ids, uuid16(company));
            const std::vector<uint8_t> data(payload + 2, payload + payload_len);
            if (company == 0x004c) {
                // Apple Continuity family.
                const uint8_t msg_type = !data.empty() ? data[0] : 0;
                const uint8_t msg_len = data.size() >= 2 ? data[1] : 0;
                if (msg_type == 0x02 && msg_len == 0x15 && data.size() >= 23) {
                    char detail[160]{};
                    std::snprintf(detail,
                                  sizeof(detail),
                                  "iBeacon %s major %u minor %u tx %d",
                                  uuid128(data.data() + 2).c_str(),
                                  static_cast<unsigned>((data[18] << 8) | data[19]),
                                  static_cast<unsigned>((data[20] << 8) | data[21]),
                                  static_cast<int>(static_cast<int8_t>(data[22])));
                    info.beacon_type = "iBeacon";
                    info.detail = detail;
                }
                else if (msg_type == 0x12) {
                    info.beacon_type = "AirTag/FindMy";
                    info.tracker = true;
                    info.detail = "Apple FindMy/Offline Finding advertisement";
                }
                else if (msg_type == 0x07) {
                    info.beacon_type = "Apple Proximity Pairing";
                    info.detail = "AirPods/Beats proximity pairing";
                }
                else if (msg_type == 0x10) {
                    info.beacon_type = "Apple Nearby Info";
                }
                else if (msg_type == 0x0f) {
                    info.beacon_type = "Apple Nearby Action";
                }
                else if (msg_type == 0x0c) {
                    info.beacon_type = "Apple Handoff";
                }
                else if (msg_type == 0x05) {
                    info.beacon_type = "Apple AirDrop";
                }
                else if (info.beacon_type.empty()) {
                    info.beacon_type = "Apple Continuity";
                }
            }
            else if (company == 0x0006) {
                // Microsoft: Swift Pair beacons carry 0x03 0x03 in the payload.
                const bool swift_pair = data.size() >= 2 && data[0] == 0x03 && data[1] == 0x03;
                info.beacon_type = swift_pair ? "Swift Pair" : "Microsoft";
                if (swift_pair) {
                    info.detail = "Microsoft Swift Pair";
                }
            }
            else if (company == 0x0075) {
                info.beacon_type = "Samsung";
                info.detail = "Samsung Electronics advertisement";
            }
        }
    }
    if (info.beacon_type.empty()) {
        if (contains_uuid(info.service_uuids, "0xFEAA")) {
            info.beacon_type = "Eddystone";
        }
        else if (contains_uuid(info.service_uuids, "0xFE2C")) {
            info.beacon_type = "Fast Pair";
        }
    }
    return info;
}

} // namespace model
