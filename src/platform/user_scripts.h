/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>
#include <vector>

namespace platform {

// Directory user-provided executable scripts are discovered from. Honours
// $THREATMATRIX_SCRIPTS; otherwise defaults to <data root>/scripts, so the
// app finds new scripts after a restart without a rebuild.
std::string user_scripts_dir();

// Regular files in `dir` that the current user may execute, sorted by name.
// Returns empty when the directory is missing or holds no executables. Pure
// enough to test against a temp dir.
std::vector<std::string> scan_user_scripts(const std::string& dir);

} // namespace platform
