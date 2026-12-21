/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "rssi_chart.h"

#include "bindings.h"
#include "theme.h"
#include "ui_const.h"

#include <algorithm>

namespace view::widgets {

RssiChart::RssiChart(lv_obj_t* parent, int32_t width, int32_t height, lv_subject_t* accent)
    : BaseWidgets(parent), width_(std::max(width, 1)), height_(std::max(height, 1)), accent_(accent) {
}

void RssiChart::build() {
    if (core_obj_ || !parent_) {
        return;
    }

    chart_ = lv_chart_create(parent_);
    core_obj_ = chart_;
    lv_obj_set_size(chart_, width_, height_);
    lv_obj_clear_flag(chart_, LV_OBJ_FLAG_SCROLLABLE);

    lv_chart_set_type(chart_, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(chart_, kMaxPoints);
    lv_chart_set_update_mode(chart_, LV_CHART_UPDATE_MODE_CIRCULAR);
    lv_chart_set_axis_range(chart_, LV_CHART_AXIS_PRIMARY_Y, kMinDbm, kMaxDbm);
    lv_chart_set_div_line_count(chart_, 3, 0);

    lv_obj_set_style_bg_color(chart_, lv_color_hex(0x0d0126), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(chart_, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(chart_, lv_color_hex(0x2a1650), LV_PART_MAIN);
    lv_obj_set_style_border_width(chart_, 1, LV_PART_MAIN);
    lv_obj_set_style_radius(chart_, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_all(chart_, 2, LV_PART_MAIN);
    lv_obj_set_style_pad_column(chart_, 0, LV_PART_MAIN);
    lv_obj_set_style_line_color(chart_, lv_color_hex(0x3d2270), LV_PART_MAIN);
    lv_obj_set_style_line_width(chart_, 1, LV_PART_MAIN);
    lv_obj_set_style_line_opa(chart_, LV_OPA_50, LV_PART_MAIN);

    lv_obj_set_style_line_width(chart_, 2, LV_PART_ITEMS);
    lv_obj_set_style_width(chart_, 0, LV_PART_INDICATOR);
    lv_obj_set_style_height(chart_, 0, LV_PART_INDICATOR);

    series_ = lv_chart_add_series(chart_, accent_color(), LV_CHART_AXIS_PRIMARY_Y);
    lv_chart_set_all_values(chart_, series_, LV_CHART_POINT_NONE);
    lv_obj_set_style_line_color(chart_, accent_color(), LV_PART_ITEMS);

    if (accent_) {
        // Recolor the trace when the accent theme changes. Tied to chart_
        // lifetime so deleting the widget never leaves a dangling observer.
        accent_observer_ = lv_subject_add_observer_obj(accent_, accent_observer_cb, chart_, this);
    }
}

void RssiChart::accent_observer_cb(lv_observer_t* observer, lv_subject_t* subject) {
    auto* self = static_cast<RssiChart*>(lv_observer_get_user_data(observer));
    if (!self || !self->chart_ || !self->series_) {
        return;
    }
    // lv_chart_add_series stores the colour by value, so a theme change must
    // re-apply it through the style of the part that paints the trace.
    lv_obj_set_style_line_color(self->chart_, lv_subject_get_color(subject), LV_PART_ITEMS);
    lv_obj_invalidate(self->chart_);
}

lv_color_t RssiChart::accent_color() const {
    return accent_ ? lv_subject_get_color(accent_) : view::reactive::theme_accent();
}

void RssiChart::add_sample(int32_t dbm) {
    if (!chart_ || !series_) {
        return;
    }
    lv_chart_set_next_value(chart_, series_, std::clamp(dbm, kMinDbm, kMaxDbm));
}

void RssiChart::reset() {
    if (!chart_ || !series_) {
        return;
    }
    lv_chart_set_all_values(chart_, series_, LV_CHART_POINT_NONE);
    lv_chart_set_x_start_point(chart_, series_, 0);
    lv_chart_refresh(chart_);
}

} // namespace view::widgets
