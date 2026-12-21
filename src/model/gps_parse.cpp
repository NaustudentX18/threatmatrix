/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "gps_parse.h"

#include <cstdlib>

namespace model {
namespace {

bool extract_number(const std::string& line, const char* key, double* out) {
    const std::string needle = std::string("\"") + key + "\"";
    const std::size_t key_pos = line.find(needle);
    if (key_pos == std::string::npos) {
        return false;
    }
    const std::size_t colon = line.find(':', key_pos + needle.size());
    if (colon == std::string::npos) {
        return false;
    }
    const char* begin = line.c_str() + colon + 1;
    char* end = nullptr;
    const double value = std::strtod(begin, &end);
    if (end == begin) {
        return false;
    }
    *out = value;
    return true;
}

} // namespace

GpsFix parse_gpsd_output(const std::string& output) {
    GpsFix fix;
    std::size_t pos = 0;
    while (pos <= output.size()) {
        const std::size_t newline = output.find('\n', pos);
        const std::string line = newline == std::string::npos ? output.substr(pos)
                                                              : output.substr(pos, newline - pos);
        if (line.find("\"TPV\"") != std::string::npos) {
            double mode = 0.0;
            double lat = 0.0;
            double lon = 0.0;
            double alt = 0.0;
            // GPSD: mode 1 = no fix, 2 = 2D fix, 3 = 3D fix. Only mode >= 2
            // is a usable position even if stale lat/lon fields are present.
            if (extract_number(line, "mode", &mode) && mode >= 2.0 &&
                extract_number(line, "lat", &lat) && extract_number(line, "lon", &lon)) {
                fix.valid = true;
                fix.lat = lat;
                fix.lon = lon;
                extract_number(line, "alt", &alt);
                fix.alt = alt;
            }
            else if (extract_number(line, "mode", &mode) && mode < 2.0) {
                fix.valid = false;
            }
        }
        if (newline == std::string::npos) {
            break;
        }
        pos = newline + 1;
    }
    return fix;
}

} // namespace model
