/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "airodump_parser.h"

#include <cstdlib>
#include <string_view>
#include <vector>

namespace model {
namespace {

std::string_view strip(const std::string& text) {
    auto view = std::string_view(text);
    const auto first = view.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) {
        return {};
    }
    const auto last = view.find_last_not_of(" \t\r\n");
    return view.substr(first, last - first + 1);
}

// Split one CSV line into fields, honouring double quotes (a quoted field
// may contain commas; "" inside quotes is an escaped quote).
std::vector<std::string> split_csv(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool in_quotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (in_quotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                }
                else {
                    in_quotes = false;
                }
            }
            else {
                current.push_back(c);
            }
        }
        else if (c == '"') {
            in_quotes = true;
        }
        else if (c == ',') {
            fields.push_back(current);
            current.clear();
        }
        else {
            current.push_back(c);
        }
    }
    fields.push_back(current);
    return fields;
}

int32_t parse_int_or_zero(const std::string& text) {
    char* end = nullptr;
    const long value = std::strtol(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0') {
        return 0;
    }
    return static_cast<int32_t>(value);
}


std::string join_tail(const std::vector<std::string>& fields, size_t start) {
    if (fields.size() <= start) {
        return {};
    }
    size_t end = fields.size();
    // Real airodump-ng AP rows end with an empty Key column; drop trailing
    // empty fields so an empty key does not become a trailing comma in the
    // ESSID, while genuine unquoted commas inside the ESSID are preserved.
    while (end > start + 1 && strip(fields[end - 1]).empty()) {
        --end;
    }
    std::string out = std::string(strip(fields[start]));
    for (size_t i = start + 1; i < end; ++i) {
        out += ",";
        out += std::string(strip(fields[i]));
    }
    return out;
}

} // namespace

AirodumpSnapshot parse_airodump_csv(const std::string& csv) {
    AirodumpSnapshot snapshot;
    enum Section { None, AccessPoints, Stations };
    Section section = None;

    size_t pos = 0;
    while (pos <= csv.size()) {
        const size_t newline = csv.find('\n', pos);
        std::string line = (newline == std::string::npos) ? csv.substr(pos)
                                                          : csv.substr(pos, newline - pos);
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }
        const bool is_last = (newline == std::string::npos);

        // Section headers switch sections; a blank line ends the current one.
        if (line.rfind("BSSID, First time seen,", 0) == 0) {
            section = AccessPoints;
        }
        else if (line.rfind("Station MAC, First time seen,", 0) == 0) {
            section = Stations;
        }
        else if (strip(line).empty()) {
            section = None;
        }
        else if (section == AccessPoints) {
            const std::vector<std::string> fields = split_csv(line);
            if (fields.size() >= 14) {
                const std::string bssid = std::string(strip(fields[0]));
                if (!bssid.empty() && bssid.rfind("BSSID", 0) != 0) {
                    AirodumpAp ap;
                    ap.bssid = bssid;
                    ap.channel = parse_int_or_zero(std::string(strip(fields[3])));
                    ap.privacy = std::string(strip(fields[5]));
                    ap.cipher = std::string(strip(fields[6]));
                    ap.auth = std::string(strip(fields[7]));
                    ap.power = parse_int_or_zero(std::string(strip(fields[8])));
                    // The ESSID may contain unquoted commas in real airodump
                    // output: join fields 13..end (empty Key column dropped).
                    ap.ssid = join_tail(fields, 13);
                    snapshot.access_points.push_back(std::move(ap));
                }
            }
        }
        else if (section == Stations) {
            const std::vector<std::string> fields = split_csv(line);
            if (fields.size() >= 7) {
                const std::string mac = std::string(strip(fields[0]));
                if (!mac.empty() && mac.rfind("Station MAC", 0) != 0) {
                    AirodumpStation station;
                    station.mac = mac;
                    station.power = parse_int_or_zero(std::string(strip(fields[3])));
                    station.packets = parse_int_or_zero(std::string(strip(fields[4])));
                    station.bssid = std::string(strip(fields[5]));
                    // Probed ESSIDs may contain commas: join fields 6..end.
                    station.probe = join_tail(fields, 6);
                    snapshot.stations.push_back(std::move(station));
                }
            }
        }

        if (is_last) {
            break;
        }
        pos = newline + 1;
    }
    return snapshot;
}

} // namespace model