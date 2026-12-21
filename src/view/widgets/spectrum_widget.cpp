/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "spectrum_widget.h"

#include "plot_util.h"
#include "theme.h"

#include <algorithm>
#include <cmath>

namespace view::widgets {

SpectrumWidget::SpectrumWidget(lv_obj_t* parent, int32_t width, int32_t height)
    : BaseWidgets(parent),
      width_(std::max(width, 1)),
      height_(std::max(height, 1)),
      buffer_(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_)),
      columns_(static_cast<std::size_t>(width_)),
      palette_(plot::intensity_palette()) {
}

void SpectrumWidget::build() {
    if (core_obj_ || !parent_) {
        return;
    }
    canvas_ = lv_canvas_create(parent_);
    core_obj_ = canvas_;
    lv_obj_remove_style_all(canvas_);
    lv_obj_set_size(canvas_, width_, height_);
    lv_obj_clear_flag(canvas_, LV_OBJ_FLAG_SCROLLABLE);
    lv_canvas_set_buffer(canvas_,
                         buffer_.data(),
                         width_,
                         height_,
                         LV_COLOR_FORMAT_RGB565);
    lv_obj_set_style_radius(canvas_, 6, 0);
    lv_obj_set_style_border_width(canvas_, 1, 0);
    lv_obj_set_style_border_color(canvas_, lv_color_hex(0x2a1650), 0);
    rebuild_palette();
    lv_subject_add_observer_obj(view::reactive::theme_accent_subject(), &SpectrumWidget::accent_observer_cb, canvas_, this);
    clear();
}

void SpectrumWidget::rebuild_palette() {
    palette_ = plot::intensity_palette();
}

void SpectrumWidget::accent_observer_cb(lv_observer_t* observer, lv_subject_t*) {
    auto* self = static_cast<SpectrumWidget*>(lv_observer_get_user_data(observer));
    if (!self) {
        return;
    }
    self->rebuild_palette();
    if (self->core_obj_) {
        self->paint();
    }
}

void SpectrumWidget::clear() {
    std::fill(buffer_.begin(), buffer_.end(), plot::rgb565(plot::kPlotBackground));
    if (core_obj_) {
        lv_obj_invalidate(core_obj_);
    }
}

void SpectrumWidget::set_frame(const std::vector<float>& bins) {
    if (!core_obj_ || !canvas_ || bins.empty()) {
        return;
    }

    const std::size_t count = bins.size();
    for (int32_t x = 0; x < width_; ++x) {
        const std::size_t begin = static_cast<std::size_t>(x) * count / static_cast<std::size_t>(width_);
        std::size_t end = static_cast<std::size_t>(x + 1) * count / static_cast<std::size_t>(width_);
        if (end <= begin) {
            end = std::min(begin + 1, count);
        }
        float peak = 0.0f;
        for (std::size_t i = begin; i < end; ++i) {
            peak = std::max(peak, std::min(1.0f, std::max(0.0f, bins[i])));
        }
        columns_[static_cast<std::size_t>(x)] = peak;
    }
    paint();
}

void SpectrumWidget::paint() {
    lv_draw_buf_t* draw_buf = lv_canvas_get_draw_buf(canvas_);
    if (!draw_buf || !draw_buf->data) {
        return;
    }
    const uint32_t stride = draw_buf->header.stride;
    auto* base = static_cast<uint8_t*>(draw_buf->data);

    const uint16_t bg = plot::rgb565(plot::kPlotBackground);
    const uint16_t grid = plot::rgb565(plot::kPlotGrid);
    const int32_t grid_step = std::max(height_ / 3, 1);

    for (int32_t x = 0; x < width_; ++x) {
        const float value = columns_[static_cast<std::size_t>(x)];
        const int32_t y_top = std::clamp(
            height_ - 1 - static_cast<int32_t>(std::lround(value * static_cast<float>(height_ - 1))),
            0,
            height_ - 1);
        const model::RgbColor fill_color =
            plot::blend(plot::kPlotBackground, palette_.color_at(0.15f + 0.55f * value), 0.72f);
        const uint16_t fill = plot::rgb565(fill_color);
        const model::RgbColor line_color = palette_.color_at(0.45f + 0.55f * value);
        const uint16_t line = plot::rgb565(line_color);
        const uint16_t glow = plot::rgb565(plot::blend(line_color, model::RgbColor{0xf4, 0xee, 0xff}, 0.55f));

        for (int32_t y = 0; y < height_; ++y) {
            uint16_t color = bg;
            if (y >= y_top) {
                // Slight vertical falloff below the trace gives the filled area
                // depth without extra per-pixel palette lookups.
                const float depth = static_cast<float>(y - y_top) / static_cast<float>(std::max(height_ - 1, 1));
                color = plot::rgb565(plot::blend(fill_color, plot::kPlotBackground, depth * 0.45f));
            }
            if (y == y_top) {
                color = line;
            }
            else if (y == y_top + 1) {
                color = glow;
            }
            if (y < y_top && grid_step > 0 && (y % grid_step == grid_step - 1)) {
                color = grid;
            }
            auto* row = reinterpret_cast<uint16_t*>(base + static_cast<std::size_t>(y) * stride);
            row[x] = color;
        }
    }
    lv_draw_buf_flush_cache(draw_buf, nullptr);
    lv_obj_invalidate(core_obj_);
}

} // namespace view::widgets
