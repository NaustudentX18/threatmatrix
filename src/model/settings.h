/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <string>

namespace model {

enum class ColorMode {
    Dark,
    Light,
};

enum class Language {
    System,
    English,
    Japanese,
    SimplifiedChinese,
};

constexpr int32_t kBrightnessMinPercent = 10;
constexpr int32_t kBrightnessMaxPercent = 100;

// Screen blank timeout in seconds; 0 means never blank.
bool is_supported_screen_timeout(int32_t seconds);
bool is_supported_rotation(int32_t degrees);

const char* language_id(Language language);
Language language_from_id(const std::string& id, Language fallback = Language::System);

// Everything the shell persists between runs. PIN material is stored as a
// salted hash, never as the PIN itself.
struct Settings {
    ColorMode color_mode{ColorMode::Dark};
    int32_t brightness_percent{80};
    int32_t screen_timeout_seconds{0};
    int32_t rotation_degrees{0};
    Language language{Language::System};
    bool pin_enabled{false};
    std::string pin_salt;
    std::string pin_hash;
    bool first_run_ack{false};

    bool dark_mode() const {
        return color_mode == ColorMode::Dark;
    }
};

} // namespace model
