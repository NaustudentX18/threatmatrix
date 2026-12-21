/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "waterfall_widget.h"

#include "plot_util.h"
#include "theme.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace view::widgets {
namespace {
constexpr std::size_t kPaletteSize = 256;
} // namespace

WaterfallWidget::WaterfallWidget(lv_obj_t* parent, int32_t width, int32_t height)
    : BaseWidgets(parent),
      width_(std::max(width, 1)),
      height_(std::max(height, 1)),
      buffer_(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_)),
      rows_(static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_)),
      columns_(static_cast<std::size_t>(width_)),
      palette_lut_(kPaletteSize),
      row_scratch_(static_cast<std::size_t>(width_)) {
    rebuild_palette_lut();
}

void WaterfallWidget::rebuild_palette_lut() {
    const model::PaletteLut palette = plot::intensity_palette();
    for (std::size_t i = 0; i < kPaletteSize; ++i) {
        palette_lut_[i] = plot::rgb565(palette.color_at(static_cast<float>(i) / static_cast<float>(kPaletteSize - 1)));
    }
}

void WaterfallWidget::accent_observer_cb(lv_observer_t* observer, lv_subject_t*) {
    auto* self = static_cast<WaterfallWidget*>(lv_observer_get_user_data(observer));
    if (!self) {
        return;
    }
    self->rebuild_palette_lut();
    if (self->core_obj_ && self->canvas_) {
        self->paint();
    }
}

void WaterfallWidget::build() {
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
    rebuild_palette_lut();
    lv_subject_add_observer_obj(view::reactive::theme_accent_subject(), &WaterfallWidget::accent_observer_cb, canvas_, this);
    clear();
}

void WaterfallWidget::clear() {
    std::fill(rows_.begin(), rows_.end(), plot::rgb565(plot::kPlotBackground));
    next_row_ = 0;
    if (core_obj_) {
        paint();
    }
}

void WaterfallWidget::push_frame(const std::vector<float>& bins) {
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
        const std::size_t index =
            std::min(static_cast<std::size_t>(std::lround(peak * static_cast<float>(kPaletteSize - 1))),
                     kPaletteSize - 1);
        row_scratch_[static_cast<std::size_t>(x)] = palette_lut_[index];
    }

    const std::size_t offset = next_row_ * static_cast<std::size_t>(width_);
    std::copy(row_scratch_.begin(), row_scratch_.end(), rows_.begin() + static_cast<std::ptrdiff_t>(offset));
    next_row_ = (next_row_ + 1) % static_cast<std::size_t>(height_);
    paint();
}

void WaterfallWidget::paint() {
    lv_draw_buf_t* draw_buf = lv_canvas_get_draw_buf(canvas_);
    if (!draw_buf || !draw_buf->data) {
        return;
    }
    const uint32_t stride = draw_buf->header.stride;
    auto* base = static_cast<uint8_t*>(draw_buf->data);
    const std::size_t row_bytes = static_cast<std::size_t>(width_) * sizeof(uint16_t);

    // next_row_ is the oldest slot: painting rows [next_row_, next_row_+1, ...)
    // wraps the circular row buffer into oldest-at-top, newest-at-bottom order.
    for (int32_t y = 0; y < height_; ++y) {
        const std::size_t source_row = (next_row_ + static_cast<std::size_t>(y)) % static_cast<std::size_t>(height_);
        std::memcpy(base + static_cast<std::size_t>(y) * stride,
                    rows_.data() + source_row * static_cast<std::size_t>(width_),
                    row_bytes);
    }
    lv_draw_buf_flush_cache(draw_buf, nullptr);
    lv_obj_invalidate(core_obj_);
}

} // namespace view::widgets
