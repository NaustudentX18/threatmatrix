/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings.h"

#include <algorithm>
#include <cstddef>

namespace model {
namespace {

bool contains(const std::vector<int32_t>& values, int32_t value) {
    return std::find(values.begin(), values.end(), value) != values.end();
}

} // namespace

const std::vector<int32_t>& supported_screen_timeouts() {
    static const std::vector<int32_t> timeouts = {0, 15, 30, 60, 120, 300, 600};
    return timeouts;
}

const std::vector<int32_t>& supported_rotations() {
    static const std::vector<int32_t> rotations = {0, 90, 180, 270};
    return rotations;
}

bool is_supported_screen_timeout(int32_t seconds) {
    return contains(supported_screen_timeouts(), seconds);
}

bool is_supported_rotation(int32_t degrees) {
    return contains(supported_rotations(), degrees);
}

int32_t cycle_supported_value(const std::vector<int32_t>& values, int32_t current, int direction) {
    if (values.empty()) {
        return current;
    }

    const auto next = std::lower_bound(values.begin(), values.end(), current);
    const bool exact = next != values.end() && *next == current;
    const auto size = static_cast<std::ptrdiff_t>(values.size());

    if (direction >= 0) {
        if (exact) {
            return values[static_cast<std::size_t>((next - values.begin() + 1) % size)];
        }
        return next != values.end() ? *next : values.front();
    }

    if (exact) {
        return values[static_cast<std::size_t>((next - values.begin() - 1 + size) % size)];
    }
    return next != values.begin() ? *(next - 1) : values.back();
}

const char* language_id(Language language) {
    switch (language) {
    case Language::System:
        return "system";
    case Language::English:
        return "en";
    case Language::Japanese:
        return "ja";
    case Language::SimplifiedChinese:
        return "zh_CN";
    }
    return "system";
}

Language language_from_id(const std::string& id, Language fallback) {
    if (id == "system") {
        return Language::System;
    }
    if (id == "en") {
        return Language::English;
    }
    if (id == "ja") {
        return Language::Japanese;
    }
    if (id == "zh_CN" || id == "zh-CN" || id == "zh") {
        return Language::SimplifiedChinese;
    }
    return fallback;
}

} // namespace model
