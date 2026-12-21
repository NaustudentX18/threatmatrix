/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "theme.h"

#include "dsp.h"

#include <cstdint>

namespace view::widgets::plot {

// RGB565 packing for a canvas buffer, independent of LVGL's colour depth.
inline uint16_t rgb565(model::RgbColor color) {
    return static_cast<uint16_t>(((static_cast<uint16_t>(color.r) & 0xF8u) << 8) |
                                 ((static_cast<uint16_t>(color.g) & 0xFCu) << 3) |
                                 ((static_cast<uint16_t>(color.b) & 0xF8u) >> 3));
}

inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return rgb565(model::RgbColor{r, g, b});
}

// Linear blend; t = 0 returns `from`, t = 1 returns `to`.
inline model::RgbColor blend(model::RgbColor from, model::RgbColor to, float t) {
    const float clamped = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    auto mix = [clamped](std::uint8_t a, std::uint8_t b) {
        return static_cast<std::uint8_t>(static_cast<float>(a) +
                                         clamped * (static_cast<float>(b) - static_cast<float>(a)));
    };
    return model::RgbColor{mix(from.r, to.r), mix(from.g, to.g), mix(from.b, to.b)};
}

inline model::RgbColor accent_rgb() {
    const lv_color_t accent = view::reactive::theme_accent();
    return model::RgbColor{accent.red, accent.green, accent.blue};
}

// Instrument-panel intensity ramp derived from the selected accent theme:
// plot background -> deep accent -> accent -> warm highlight -> near-white.
// Low values sit on the plot background.
inline model::PaletteLut intensity_palette() {
    const model::RgbColor accent = accent_rgb();
    const model::RgbColor bg{0x0d, 0x01, 0x26};
    const model::RgbColor deep = blend(bg, accent, 0.35f);
    const model::RgbColor mid = blend(bg, accent, 0.72f);
    const model::RgbColor warm = blend(accent, model::RgbColor{0xf2, 0x82, 0x5a}, 0.45f);
    const model::RgbColor bright = blend(accent, model::RgbColor{0xf4, 0xee, 0xff}, 0.55f);
    return model::PaletteLut({
        bg,
        deep,
        mid,
        accent,
        warm,
        bright,
        model::RgbColor{0xf4, 0xee, 0xff},
    });
}

inline constexpr model::RgbColor kPlotBackground{0x0d, 0x01, 0x26};
inline constexpr model::RgbColor kPlotGrid{0x2a, 0x16, 0x50};

} // namespace view::widgets::plot
