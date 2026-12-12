/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace platform {

// Picks the panel framebuffer from the contents of /proc/fb.
// Returns "/dev/fbN" for the first entry whose name looks like the on-board
// panel (mipi / panel / lcd) and not like an HDMI output, or an empty string
// when nothing matches. Pure: the caller supplies the file contents.
std::string select_panel_framebuffer(const std::string& proc_fb_contents);

// Resolves the framebuffer device to open:
//   1. LV_LINUX_FBDEV_DEVICE when set and non-empty,
//   2. the panel entry found in /proc/fb,
//   3. the compiled-in fallback (APP_FRAMEBUFFER_DEVICE).
// Never hard-codes /dev/fb0 when a panel entry exists.
std::string detect_framebuffer_device(const std::string& fallback);

} // namespace platform
