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

// Panadapter spectrum trace on an lv_canvas. Takes a frame of normalised bin
// values [0, 1] (the output of model::SpectrumPipeline), resamples it to the
// canvas width with per-column max, and paints a filled trace with a bright
// line. Painting is O(width * height) and allocates nothing after build().
class SpectrumWidget : public BaseWidgets {
  public:
    SpectrumWidget(lv_obj_t* parent, int32_t width, int32_t height);

    void build() override;

    // `bins` are normalised [0, 1]. Empty input is ignored.
    void set_frame(const std::vector<float>& bins);

  private:
    void paint();
    void clear();
    void rebuild_palette();
    static void accent_observer_cb(lv_observer_t* observer, lv_subject_t* subject);

    int32_t width_;
    int32_t height_;
    lv_obj_t* canvas_{nullptr};
    std::vector<uint16_t> buffer_;
    std::vector<float> columns_;
    model::PaletteLut palette_;
};

} // namespace view::widgets
