/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace platform {

// Writable per-user configuration file. Desktop builds use the build-time
// APP_CONFIG_FILE; device builds use XDG_CONFIG_HOME or $HOME/.config.
std::string config_file_path();

// Writable directory for captures and other app data.
std::string data_root();

// Creates the directory (and parents). Returns false and fills error on failure.
bool ensure_directory(const std::string& path, std::string& error);

} // namespace platform
