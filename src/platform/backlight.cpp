/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "backlight.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>

namespace platform {
namespace {

constexpr const char* kBacklightRoot = "/sys/class/backlight";

std::filesystem::path first_backlight() {
    std::error_code error;
    const std::filesystem::path root(kBacklightRoot);
    if (!std::filesystem::is_directory(root, error)) {
        return {};
    }
    for (const auto& entry : std::filesystem::directory_iterator(root, error)) {
        if (error) {
            break;
        }
        if (std::filesystem::exists(entry.path() / "brightness", error)) {
            return entry.path();
        }
    }
    return {};
}

bool read_int_file(const std::filesystem::path& path, int32_t& value) {
    std::ifstream input(path);
    if (!input) {
        return false;
    }
    input >> value;
    return !input.fail();
}

} // namespace

bool set_brightness_percent(int32_t percent, std::string& error) {
    error.clear();
    const auto backlight = first_backlight();
    if (backlight.empty()) {
        error = "no backlight is exposed under /sys/class/backlight";
        return false;
    }

    int32_t maximum = 0;
    if (!read_int_file(backlight / "max_brightness", maximum) || maximum <= 0) {
        error = "could not read max_brightness";
        return false;
    }

    const int32_t clamped = std::clamp(percent, 0, 100);
    const int32_t level = std::max(1, maximum * clamped / 100);

    std::ofstream output(backlight / "brightness");
    if (!output) {
        error = "could not open brightness for writing";
        return false;
    }
    output << level;
    if (!output) {
        error = "could not write brightness";
        return false;
    }
    return true;
}

int32_t read_brightness_percent() {
    const auto backlight = first_backlight();
    if (backlight.empty()) {
        return -1;
    }
    int32_t maximum = 0;
    int32_t current = 0;
    if (!read_int_file(backlight / "max_brightness", maximum) || maximum <= 0 ||
        !read_int_file(backlight / "brightness", current)) {
        return -1;
    }
    return std::clamp(current * 100 / maximum, 0, 100);
}

} // namespace platform
