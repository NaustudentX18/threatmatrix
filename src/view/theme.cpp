/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "theme.h"

#include "subjects.h"
#include "ui_const.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

namespace view {
namespace {

lv_color_t mix(lv_color_t from, lv_color_t to, float ratio) {
    const float clamped = std::clamp(ratio, 0.0F, 1.0F);
    auto channel = [clamped](uint8_t start, uint8_t end) {
        const float value =
            static_cast<float>(start) + (static_cast<float>(end) - static_cast<float>(start)) * clamped;
        return static_cast<uint8_t>(value + 0.5F);
    };
    return lv_color_make(
        channel(from.red, to.red), channel(from.green, to.green), channel(from.blue, to.blue));
}

::reactive::ColorSubject g_accent_subject{lv_color_hex(color::kAccentPink)};

} // namespace

ThemePalette palette(bool dark_mode) {
    const lv_color_t accent = reactive::theme_accent();
    if (dark_mode) {
        return {
            lv_color_hex(color::dark::kBody),
            lv_color_hex(color::dark::kCard),
            lv_color_hex(color::dark::kAction),
            lv_color_hex(color::dark::kButton),
            lv_color_hex(color::dark::kBorder),
            lv_color_hex(color::dark::kTextPrimary),
            lv_color_hex(color::dark::kTextDisabled),
            accent,
            lv_color_hex(color::dark::kInfo),
            lv_color_hex(color::dark::kSuccess),
            lv_color_hex(color::dark::kWarning),
            lv_color_hex(color::dark::kError),
        };
    }

    return {
        lv_color_hex(color::light::kBody),
        lv_color_hex(color::light::kCard),
        lv_color_hex(color::light::kAction),
        lv_color_hex(color::light::kButton),
        lv_color_hex(color::light::kBorder),
        lv_color_hex(color::light::kTextPrimary),
        lv_color_hex(color::light::kTextDisabled),
        accent,
        lv_color_hex(color::light::kInfo),
        lv_color_hex(color::light::kSuccess),
        lv_color_hex(color::light::kWarning),
        lv_color_hex(color::light::kError),
    };
}

const char* accent_theme_id(AccentTheme theme) {
    switch (theme) {
    case AccentTheme::Pink:
        return "pink";
    case AccentTheme::Orange:
        return "orange";
    case AccentTheme::Teal:
        return "teal";
    case AccentTheme::Blue:
        return "blue";
    case AccentTheme::Violet:
        return "violet";
    case AccentTheme::Emerald:
        return "emerald";
    case AccentTheme::Amber:
        return "amber";
    case AccentTheme::Cyan:
        return "cyan";
    }
    return "pink";
}

bool accent_theme_from_id(const char* id, AccentTheme& out) {
    if (!id) {
        return false;
    }
    const std::string value = id;
    if (value == "pink") {
        out = AccentTheme::Pink;
        return true;
    }
    if (value == "orange") {
        out = AccentTheme::Orange;
        return true;
    }
    if (value == "teal") {
        out = AccentTheme::Teal;
        return true;
    }
    if (value == "blue") {
        out = AccentTheme::Blue;
        return true;
    }
    if (value == "violet") {
        out = AccentTheme::Violet;
        return true;
    }
    if (value == "emerald") {
        out = AccentTheme::Emerald;
        return true;
    }
    if (value == "amber") {
        out = AccentTheme::Amber;
        return true;
    }
    if (value == "cyan") {
        out = AccentTheme::Cyan;
        return true;
    }
    return false;
}

lv_color_t accent_theme_color(AccentTheme theme) {
    switch (theme) {
    case AccentTheme::Pink:
        return lv_color_hex(color::kAccentPink);
    case AccentTheme::Orange:
        return lv_color_hex(color::kAccentOrange);
    case AccentTheme::Teal:
        return lv_color_hex(color::kAccentTeal);
    case AccentTheme::Blue:
        return lv_color_hex(color::kAccentBlue);
    case AccentTheme::Violet:
        return lv_color_hex(color::kAccentViolet);
    case AccentTheme::Emerald:
        return lv_color_hex(color::kAccentEmerald);
    case AccentTheme::Amber:
        return lv_color_hex(color::kAccentAmber);
    case AccentTheme::Cyan:
        return lv_color_hex(color::kAccentCyan);
    }
    return lv_color_hex(color::kAccentPink);
}

const char* accent_theme_label(AccentTheme theme) {
    switch (theme) {
    case AccentTheme::Pink:
        return "Pink";
    case AccentTheme::Orange:
        return "Orange";
    case AccentTheme::Teal:
        return "Teal";
    case AccentTheme::Blue:
        return "Blue";
    case AccentTheme::Violet:
        return "Violet";
    case AccentTheme::Emerald:
        return "Emerald";
    case AccentTheme::Amber:
        return "Amber";
    case AccentTheme::Cyan:
        return "Cyan";
    }
    return "Pink";
}

const AccentTheme* accent_themes() {
    static const std::array<AccentTheme, 8> themes = {AccentTheme::Pink,    AccentTheme::Orange,
                                                      AccentTheme::Teal,    AccentTheme::Blue,
                                                      AccentTheme::Violet,  AccentTheme::Emerald,
                                                      AccentTheme::Amber,   AccentTheme::Cyan};
    return themes.data();
}

std::size_t accent_theme_count() {
    return 8;
}

AccentTheme cycle_accent_theme(AccentTheme current, int direction) {
    const auto* themes = accent_themes();
    const std::size_t size = accent_theme_count();
    std::size_t index = static_cast<std::size_t>(current) % size;
    if (direction >= 0) {
        index = (index + 1) % size;
    }
    else {
        index = (index + size - 1) % size;
    }
    return themes[index];
}

void apply_lvgl_theme(lv_display_t* display, bool dark_mode, const lv_font_t* font) {
    if (!display) {
        return;
    }

    const auto colors = palette(dark_mode);
    lv_theme_t* theme =
        lv_theme_default_init(display, colors.primary, colors.info, dark_mode, font);
    lv_display_set_theme(display, theme);
}

namespace reactive {

lv_color_t theme_accent() {
    return g_accent_subject.value();
}

void set_theme_accent(lv_color_t accent) {
    g_accent_subject.set(accent);
}

lv_subject_t* theme_accent_subject() {
    return g_accent_subject.native();
}

} // namespace reactive

lv_color_t accent_ramp(float t) {
    const lv_color_t accent = reactive::theme_accent();
    const lv_color_t warm = mix(accent, lv_color_hex(color::kAccentOrange), 0.35F);
    const lv_color_t bright = mix(accent, lv_color_hex(0xf4eeff), 0.55F);
    const float clamped = std::clamp(t, 0.0F, 1.0F);
    return clamped < 0.5F ? mix(accent, warm, clamped * 2.0F) : mix(warm, bright, (clamped - 0.5F) * 2.0F);
}

} // namespace view
