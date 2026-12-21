/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_widget.h"
#include "dsp.h"

#include <cstdint>
#include <vector>

namespace view::widgets {

// Scrolling spectrogram on an lv_canvas. Each push_frame() turns one
// normalised [0, 1] bin frame into a single coloured scanline, stores it in a
// circular row buffer, and paints the visible rows oldest (top) to newest
// (bottom). Work per frame is O(width * height) with no per-frame allocation.
class WaterfallWidget : public BaseWidgets {
  public:
    WaterfallWidget(lv_obj_t* parent, int32_t width, int32_t height);

    void build() override;

    void push_frame(const std::vector<float>& bins);
    void clear();

  private:
    void paint();
    void rebuild_palette_lut();
    static void accent_observer_cb(lv_observer_t* observer, lv_subject_t* subject);

    int32_t width_;
    int32_t height_;
    lv_obj_t* canvas_{nullptr};
    std::vector<uint16_t> buffer_;
    std::vector<uint16_t> rows_;
    std::size_t next_row_{0};
    std::vector<float> columns_;
    std::vector<uint16_t> palette_lut_;
    std::vector<uint16_t> row_scratch_;
};

} // namespace view::widgets
