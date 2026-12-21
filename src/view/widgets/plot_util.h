/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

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

// Brand intensity ramp for plots: dark purple base -> blue -> teal -> orange
// -> pink -> near-white. Low values sit on the plot background.
inline model::PaletteLut intensity_palette() {
    return model::PaletteLut({
        model::RgbColor{0x13, 0x01, 0x33},
        model::RgbColor{0x2a, 0x1a, 0x5e},
        model::RgbColor{0x3c, 0x79, 0xb8},
        model::RgbColor{0x5a, 0xbb, 0xa7},
        model::RgbColor{0xf2, 0x82, 0x5a},
        model::RgbColor{0xe7, 0x46, 0x70},
        model::RgbColor{0xf4, 0xee, 0xff},
    });
}

inline constexpr model::RgbColor kPlotBackground{0x0d, 0x01, 0x26};
inline constexpr model::RgbColor kPlotGrid{0x2a, 0x16, 0x50};

} // namespace view::widgets::plot
