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

// Compact live bar chart on an lv_canvas (e.g. packets per channel, top
// clients, APs per channel, alerts per source). Values are arbitrary
// non-negative magnitudes normalised to the tallest bar. Repainting is
// O(width * height) and allocates nothing after build().
class BarChartWidget : public BaseWidgets {
  public:
    BarChartWidget(lv_obj_t* parent, int32_t width, int32_t height);

    void build() override;

    void set_values(const std::vector<float>& values);
    void clear();

  private:
    void paint();
    void rebuild_palette();
    static void accent_observer_cb(lv_observer_t* observer, lv_subject_t* subject);

    int32_t width_;
    int32_t height_;
    lv_obj_t* canvas_{nullptr};
    std::vector<uint16_t> buffer_;
    std::vector<float> values_;
    model::PaletteLut palette_;
};

} // namespace view::widgets
