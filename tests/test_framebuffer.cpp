/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "framebuffer.h"
#include "test_support.h"

#include <cstdlib>
#include <string>

TEST(framebuffer_selects_mipi_panel) {
    CHECK_EQ(platform::select_panel_framebuffer("0 panel-mipi-dbid\n1 hdmi\n"), std::string("/dev/fb0"));
}

TEST(framebuffer_skips_hdmi_only) {
    CHECK_EQ(platform::select_panel_framebuffer("0 hdmi-a\n1 hdmi-b\n"), std::string(""));
}

TEST(framebuffer_matches_lcd_and_panel_names) {
    CHECK_EQ(platform::select_panel_framebuffer("0 st7789v\n1 lcd-panel\n"), std::string("/dev/fb1"));
}

TEST(framebuffer_ignores_malformed_lines) {
    CHECK_EQ(platform::select_panel_framebuffer("garbage\nx mipi\n2 panel-mipi\n"), std::string("/dev/fb2"));
}

TEST(framebuffer_empty_input) {
    CHECK_EQ(platform::select_panel_framebuffer(""), std::string(""));
}

TEST(framebuffer_env_override_wins) {
    ::setenv("LV_LINUX_FBDEV_DEVICE", "/dev/fb7", 1);
    CHECK_EQ(platform::detect_framebuffer_device("/dev/fb0"), std::string("/dev/fb7"));
    ::unsetenv("LV_LINUX_FBDEV_DEVICE");
}

TEST(framebuffer_falls_back_when_nothing_matches) {
    ::unsetenv("LV_LINUX_FBDEV_DEVICE");
    // On a host without a panel entry in /proc/fb the fallback is used.
    const std::string detected = platform::detect_framebuffer_device("/dev/fb9");
    CHECK(!detected.empty());
}
