/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace model {

// Parses `aireplay-ng --test <iface>` output. Returns true only when the tool
// reported "Injection is working!"; false for "NOT working" or inconclusive.
bool parse_aireplay_injection_ok(const std::string& output);

} // namespace model
