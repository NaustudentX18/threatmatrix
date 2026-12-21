/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>
#include <vector>

namespace model {
namespace catalog {

// Shell fragments shared by the catalog scripts. Interface discovery picks a
// wireless interface that is NOT the default-route uplink; the uplink is never
// switched to monitor mode by a catalog row.
extern const char* kMonitorOnScript;
extern const char* kMonitorOffScript;
extern const char* kRogueApScript;

// rfkill/process control rows all exec the same installed script with a
// different action argument.
std::vector<std::string> radio_ctl(const char* action);

} // namespace catalog
} // namespace model
