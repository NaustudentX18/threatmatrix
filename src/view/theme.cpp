/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "theme.h"

#include "ui_const.h"

#include <algorithm>
#include <array>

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

} // namespace

ThemePalette palette(bool dark_mode) {
    if (dark_mode) {
        return {
            lv_color_hex(color::dark::kBody),
            lv_color_hex(color::dark::kCard),
            lv_color_hex(color::dark::kAction),
            lv_color_hex(color::dark::kButton),
            lv_color_hex(color::dark::kBorder),
            lv_color_hex(color::dark::kTextPrimary),
            lv_color_hex(color::dark::kTextDisabled),
            lv_color_hex(color::dark::kPrimary),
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
        lv_color_hex(color::light::kPrimary),
        lv_color_hex(color::light::kInfo),
        lv_color_hex(color::light::kSuccess),
        lv_color_hex(color::light::kWarning),
        lv_color_hex(color::light::kError),
    };
}

void apply_lvgl_theme(lv_display_t* display, bool dark_mode, const lv_font_t* font) {
    if (!display) {
        return;
    }

    const auto colors = palette(dark_mode);
    lv_theme_t* theme = lv_theme_default_init(display, colors.primary, colors.info, dark_mode, font);
    lv_display_set_theme(display, theme);
}

lv_color_t accent_ramp(float t) {
    static const std::array<lv_color_t, 4> stops = {
        lv_color_hex(color::kAccentPink),
        lv_color_hex(color::kAccentOrange),
        lv_color_hex(color::kAccentTeal),
        lv_color_hex(color::kAccentBlue),
    };

    const float clamped = std::clamp(t, 0.0F, 1.0F);
    const float scaled = clamped * static_cast<float>(stops.size() - 1);
    const auto index = static_cast<std::size_t>(scaled);
    if (index >= stops.size() - 1) {
        return stops.back();
    }
    return mix(stops[index], stops[index + 1], scaled - static_cast<float>(index));
}

} // namespace view
