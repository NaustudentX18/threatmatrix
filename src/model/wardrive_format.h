/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "gps_parse.h"
#include "wifi_scan.h"

#include <string>
#include <vector>

namespace model {

// Standard WiGLE CSV 1.4 export for the scanned APs at the given GPS fix.
// Requires a valid fix (returns empty when fix.valid is false).
std::string format_wigle_csv(const std::vector<ApInfo>& aps, const GpsFix& fix, const std::string& timestamp);

// GPX 1.1 waypoint file for the scanned APs at the given GPS fix. Returns
// empty when fix.valid is false.
std::string format_gpx(const std::vector<ApInfo>& aps, const GpsFix& fix, const std::string& timestamp);

} // namespace model
