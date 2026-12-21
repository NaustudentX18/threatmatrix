/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "subjects.h"

#include "lvgl.h"

#include <cstddef>

namespace view {

constexpr int kScreenWidth = 320;
constexpr int kScreenHeight = 170;
constexpr int kTitleBarHeight = 30;
constexpr int kNavBarHeight = 30;
constexpr int kContentHeight = kScreenHeight - kTitleBarHeight - kNavBarHeight;

struct ThemePalette {
    lv_color_t background;
    lv_color_t surface;
    lv_color_t bar;
    lv_color_t button;
    lv_color_t border;
    lv_color_t text;
    lv_color_t text_disabled;
    lv_color_t primary;
    lv_color_t info;
    lv_color_t success;
    lv_color_t warning;
    lv_color_t error;
    // Accent theme (pink/orange/teal/blue from mark.svg). Focus rings,
    // glyphs and traces use this; body text keeps the text tokens.
    lv_color_t accent;
};

ThemePalette palette(bool dark_mode);

// Accent theme ids. Persisted in settings as display.accent.
enum class AccentTheme : uint8_t {
    Pink = 0,
    Orange,
    Teal,
    Blue,
    Violet,
    Emerald,
    Amber,
    Cyan,
};

const char* accent_theme_id(AccentTheme theme);
bool accent_theme_from_id(const char* id, AccentTheme& out);
lv_color_t accent_theme_color(AccentTheme theme);
const char* accent_theme_label(AccentTheme theme);
const AccentTheme* accent_themes();
std::size_t accent_theme_count();
// Ascending id cycle used by the Settings adjust rows, wrapping at both ends.
AccentTheme cycle_accent_theme(AccentTheme current, int direction);

void apply_lvgl_theme(lv_display_t* display, bool dark_mode, const lv_font_t* font = LV_FONT_DEFAULT);

// Reactive accent: consumers call this on theme change, never a cached
// constant. Backed by a subject set at startup and from Settings.
namespace reactive {

lv_color_t theme_accent();
void set_theme_accent(lv_color_t accent);
lv_subject_t* theme_accent_subject();

} // namespace reactive

// Brand accent ramp: t in [0, 1] runs the selected accent -> orange -> teal
// -> blue.
lv_color_t accent_ramp(float t);

} // namespace view
