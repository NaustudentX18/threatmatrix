/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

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

// The closed sets the shell cycles through, ascending.
const std::vector<int32_t>& supported_screen_timeouts();
const std::vector<int32_t>& supported_rotations();

// Next value in an ascending set, wrapping at both ends. `direction` is +1
// or -1; a `current` value outside the set snaps to the next supported value
// in the direction of travel.
int32_t cycle_supported_value(const std::vector<int32_t>& values, int32_t current, int direction);

const char* language_id(Language language);
Language language_from_id(const std::string& id, Language fallback = Language::System);

// Accent theme selector values. These ids are persisted as display.accent
// and cycled by the Settings "Accent theme" row.
enum class AccentThemeId {
    Pink,
    Orange,
    Teal,
    Blue,
    Violet,
    Emerald,
    Amber,
    Cyan,
};

// Everything the shell persists between runs. PIN material is stored as a
// salted hash, never as the PIN itself.
struct Settings {
    ColorMode color_mode{ColorMode::Dark};
    AccentThemeId accent_theme{AccentThemeId::Pink};
    int32_t brightness_percent{80};
    int32_t screen_timeout_seconds{0};
    int32_t rotation_degrees{0};
    Language language{Language::System};
    bool pin_enabled{false};
    std::string pin_salt;
    std::string pin_hash;
    bool first_run_ack{false};
    // Where "Export loot" copies the loot tree (e.g. an SMB mount or a
    // directory on the PC). Empty disables the export action.
    std::string export_dest;

    bool dark_mode() const {
        return color_mode == ColorMode::Dark;
    }
};

} // namespace model
