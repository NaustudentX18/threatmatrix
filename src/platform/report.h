/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace platform {

enum class ReportFormat {
    Markdown,
    Html,
    Json,
};

// Builds a report from the current loot tree + engagement metadata and writes
// it under the loot root. Returns the written path, empty on failure.
std::string generate_report(ReportFormat format, std::string* error = nullptr);

// Runs the packaged package_loot.py helper (resolved by the caller) to create
// a ZIP of the loot tree with a SHA256SUMS member. Returns the zip path.
bool package_loot_zip(const std::string& helper_script, std::string* out_path, std::string* error = nullptr);

} // namespace platform
