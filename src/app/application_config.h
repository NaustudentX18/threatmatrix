/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "settings.h"

#include <string>

namespace app {

// Reads the settings file. Missing file is not an error: settings keep their
// defaults and the function returns false with an explanatory error. An
// invalid value for a known key is an error.
bool load_settings(const std::string& path, model::Settings& settings, std::string& error);

// Writes the settings back, preserving comments and unknown keys in the file.
bool save_settings(const std::string& path, const model::Settings& settings, std::string& error);

} // namespace app
