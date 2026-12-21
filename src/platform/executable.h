/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace platform {

// Resolves `name` to an executable path. Explicit paths (containing '/') are
// checked as-is. Bare names are searched on $PATH and then the conventional
// sbin directories, because systemd user services and non-login shells often
// omit /usr/sbin and /sbin from PATH - and `iw`, `powertop` and friends live
// there. Returns an empty string when nothing executable was found.
std::string find_executable(const std::string& name);

} // namespace platform
