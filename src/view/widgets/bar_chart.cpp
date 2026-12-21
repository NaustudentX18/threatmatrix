/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "bar_chart.h"

#include "plot_util.h"
#include "theme.h"

#include <algorithm>
#include <cmath>

namespace view::widgets {

BarChartWidget::BarChartWidget(lv_obj_t* parent, int32_t width, int32_t height)
    : BaseWidgets(parent),
      width_(std::max(width, 1)),
      height_(std::max(height, 1)),
      buffer_(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_)),
      palette_(plot::intensity_palette()) {
}

void BarChartWidget::build() {
    if (core_obj_ || !parent_) {
        return;
    }
    canvas_ = lv_canvas_create(parent_);
    core_obj_ = canvas_;
    lv_obj_remove_style_all(canvas_);
    lv_obj_set_size(canvas_, width_, height_);
    lv_obj_clear_flag(canvas_, LV_OBJ_FLAG_SCROLLABLE);
    lv_canvas_set_buffer(canvas_, buffer_.data(), width_, height_, LV_COLOR_FORMAT_RGB565);
    lv_obj_set_style_radius(canvas_, 6, 0);
    lv_obj_set_style_border_width(canvas_, 1, 0);
    lv_obj_set_style_border_color(canvas_, lv_color_hex(0x2a1650), 0);
    rebuild_palette();
    lv_subject_add_observer_obj(view::reactive::theme_accent_subject(),
                                &BarChartWidget::accent_observer_cb,
                                canvas_,
                                this);
    clear();
}

void BarChartWidget::rebuild_palette() {
    palette_ = plot::intensity_palette();
}

void BarChartWidget::accent_observer_cb(lv_observer_t* observer, lv_subject_t*) {
    auto* self = static_cast<BarChartWidget*>(lv_observer_get_user_data(observer));
    if (!self) {
        return;
    }
    self->rebuild_palette();
    if (self->core_obj_) {
        self->paint();
    }
}

void BarChartWidget::clear() {
    values_.clear();
    std::fill(buffer_.begin(), buffer_.end(), plot::rgb565(plot::kPlotBackground));
    if (core_obj_ && canvas_) {
        lv_draw_buf_t* draw_buf = lv_canvas_get_draw_buf(canvas_);
        if (draw_buf) {
            lv_draw_buf_flush_cache(draw_buf, nullptr);
        }
        lv_obj_invalidate(core_obj_);
    }
}

void BarChartWidget::set_values(const std::vector<float>& values) {
    if (!core_obj_ || !canvas_) {
        return;
    }
    values_.clear();
    values_.reserve(values.size());
    for (float value : values) {
        values_.push_back(std::isfinite(value) ? std::max(0.0f, value) : 0.0f);
    }
    paint();
}

void BarChartWidget::paint() {
    lv_draw_buf_t* draw_buf = canvas_ ? lv_canvas_get_draw_buf(canvas_) : nullptr;
    if (!draw_buf || !draw_buf->data) {
        return;
    }
    const uint32_t stride = draw_buf->header.stride;
    auto* base = static_cast<uint8_t*>(draw_buf->data);

    const uint16_t bg = plot::rgb565(plot::kPlotBackground);
    const uint16_t grid = plot::rgb565(plot::kPlotGrid);
    std::fill(buffer_.begin(), buffer_.end(), bg);

    const int32_t grid_rows = 3;
    for (int32_t g = 1; g <= grid_rows; ++g) {
        const int32_t y = static_cast<int32_t>(std::lround(static_cast<double>(g) * (height_ - 1) / (grid_rows + 1)));
        auto* row = reinterpret_cast<uint16_t*>(base + static_cast<std::size_t>(y) * stride);
        for (int32_t x = 0; x < width_; ++x) {
            row[x] = grid;
        }
    }

    if (!values_.empty()) {
        const auto max_it = std::max_element(values_.begin(), values_.end());
        const float max_value = max_it != values_.end() ? *max_it : 0.0f;
        const float scale = max_value > 0.0f ? max_value : 1.0f;
        const int32_t count = static_cast<int32_t>(values_.size());
        const int32_t slot = std::max(width_ / std::max(count, 1), 1);
        const int32_t bar_width = std::max(slot - 1, 1);
        const int32_t pad_top = 2;
        const int32_t usable_height = std::max(height_ - pad_top, 1);

        for (int32_t i = 0; i < count; ++i) {
            const float normalized = values_[static_cast<std::size_t>(i)] / scale;
            if (normalized <= 0.0f) {
                continue;
            }
            const int32_t bar_height =
                std::clamp(static_cast<int32_t>(std::ceil(normalized * static_cast<float>(usable_height))),
                           1,
                           usable_height);
            const int32_t x0 = i * slot + (slot - bar_width) / 2;
            const int32_t y_top = height_ - bar_height;
            const uint16_t body =
                plot::rgb565(palette_.color_at(0.18f + 0.62f * normalized));
            const uint16_t cap = plot::rgb565(plot::blend(palette_.color_at(0.5f + 0.5f * normalized),
                                                          model::RgbColor{0xf4, 0xee, 0xff},
                                                          0.5f));
            for (int32_t y = y_top; y < height_; ++y) {
                auto* row = reinterpret_cast<uint16_t*>(base + static_cast<std::size_t>(y) * stride);
                for (int32_t x = x0; x < x0 + bar_width && x < width_; ++x) {
                    if (x >= 0) {
                        row[x] = (y == y_top) ? cap : body;
                    }
                }
            }
        }
    }

    lv_draw_buf_flush_cache(draw_buf, nullptr);
    lv_obj_invalidate(core_obj_);
}

} // namespace view::widgets
