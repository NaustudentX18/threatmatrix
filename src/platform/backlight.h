/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace platform {

// Sets the panel backlight through sysfs. Returns false with an explanation
// when no backlight is exposed (the desktop build, or a device without one).
bool set_brightness_percent(int32_t percent, std::string& error);

// Reads the current backlight level as a percentage, or -1 when unavailable.
int32_t read_brightness_percent();

} // namespace platform
