/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_widget.h"

#include <cstdint>

namespace view::widgets {

// RSSI time series on an lv_chart. The series holds a capped number of points
// and advances in LVGL's circular update mode, so each new sample only
// invalidates the affected point. Values outside [-100, 0] dBm are clamped to
// the axis range.
class RssiChart : public BaseWidgets {
  public:
    static constexpr uint32_t kMaxPoints = 64;
    static constexpr int32_t kMinDbm = -100;
    static constexpr int32_t kMaxDbm = 0;

    RssiChart(lv_obj_t* parent, int32_t width, int32_t height,
              lv_subject_t* accent = nullptr);

    void build() override;

    void add_sample(int32_t dbm);
    void reset();

  private:
    int32_t width_;
    int32_t height_;
    lv_obj_t* chart_{nullptr};
    lv_subject_t* accent_{nullptr};
    lv_chart_series_t* series_{nullptr};
    lv_observer_t* accent_observer_{nullptr};

    lv_color_t accent_color() const;
    static void accent_observer_cb(lv_observer_t* observer, lv_subject_t* subject);
};

} // namespace view::widgets
