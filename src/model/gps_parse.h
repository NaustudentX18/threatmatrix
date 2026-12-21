/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace model {

struct GpsFix {
    bool valid{false};
    double lat{0.0};
    double lon{0.0};
    double alt{0.0};
};

// Parses gpsd JSON output (lines containing {"class":"TPV",...}) and returns
// the last TPV with a 2D/3D fix (mode >= 2 and lat/lon present). Invalid when
// no such line exists.
GpsFix parse_gpsd_output(const std::string& output);

} // namespace model
