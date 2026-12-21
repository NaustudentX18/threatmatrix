/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "navbar.h"

#include "asset_manager.h"
#include "bindings.h"
#include "theme.h"

#include <algorithm>

namespace view::widgets {
namespace {

constexpr int32_t kBarPadding = 4;
constexpr int32_t kHintGap = 4;

} // namespace

NavBar::NavBar(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseWidgets(parent), view_model_(view_model), assets_(assets) {
}

NavBar::~NavBar() = default;

void NavBar::build() {
    if (core_obj_ || !parent_) {
        return;
    }

    core_obj_ = lv_obj_create(parent_);
    lv_obj_remove_style_all(core_obj_);
    lv_obj_set_size(core_obj_, LV_PCT(100), view::kNavBarHeight);
    lv_obj_align(core_obj_, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_clear_flag(core_obj_, LV_OBJ_FLAG_SCROLLABLE);
    ::reactive::bind_theme(core_obj_, view_model_.dark_mode_subject(), ::reactive::ThemeRole::Bar);

    hints_row_ = lv_obj_create(core_obj_);
    lv_obj_remove_style_all(hints_row_);
    lv_obj_set_size(hints_row_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(hints_row_, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(hints_row_, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_hor(hints_row_, 4, 0);
    lv_obj_clear_flag(hints_row_, LV_OBJ_FLAG_SCROLLABLE);

    set_hints({});
}

void NavBar::set_hints(std::vector<NavHint> hints) {
    hints_ = std::move(hints);
    if (!hints_row_) {
        return;
    }

    lv_obj_clean(hints_row_);

    const auto count = static_cast<int32_t>(hints_.size());
    if (count == 0) {
        return;
    }

    const lv_font_t* key_font = assets_.load_standard_font(10);
    const lv_font_t* action_font = assets_.load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* key_face = key_font ? key_font : &lv_font_montserrat_10;
    const lv_font_t* action_face = action_font ? action_font : &lv_font_montserrat_10;

    // Hint items tile the bar, so the widths follow the hint count instead of
    // assuming three hints. The key column is as wide as the widest key, so
    // the action text gets whatever is left.
    const int32_t item_width = (view::kScreenWidth - 2 * kBarPadding) / count;
    int32_t widest_key = 0;
    for (const auto& hint : hints_) {
        lv_point_t size{};
        lv_text_get_size(&size, hint.key.c_str(), key_face, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
        widest_key = std::max(widest_key, static_cast<int32_t>(size.x));
    }
    const int32_t key_width = std::min(widest_key + 2, item_width * 2 / 3);
    const int32_t action_width = item_width - key_width - kHintGap;

    for (const auto& hint : hints_) {
        auto* item = lv_obj_create(hints_row_);
        lv_obj_remove_style_all(item);
        lv_obj_set_size(item, item_width, LV_PCT(100));
        lv_obj_set_flex_flow(item, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_clear_flag(item, LV_OBJ_FLAG_SCROLLABLE);

        // A fixed one-line height is what makes the dot mode work: without it
        // LVGL grows the label to fit the wrapped text and never dots it.
        auto* key = lv_label_create(item);
        lv_label_set_text(key, hint.key.c_str());
        lv_label_set_long_mode(key, LV_LABEL_LONG_DOT);
        lv_obj_set_size(key, key_width, lv_font_get_line_height(key_face));
        lv_obj_set_style_text_font(key, key_face, 0);
        lv_obj_set_style_text_align(key, LV_TEXT_ALIGN_RIGHT, 0);
        ::reactive::bind_theme(key, view_model_.dark_mode_subject(), ::reactive::ThemeRole::Text);

        auto* action = lv_label_create(item);
        lv_label_set_text(action, hint.action.c_str());
        lv_label_set_long_mode(action, LV_LABEL_LONG_DOT);
        lv_obj_set_size(action, action_width, lv_font_get_line_height(action_face));
        lv_obj_set_style_margin_left(action, kHintGap, 0);
        lv_obj_set_style_text_font(action, action_face, 0);
        ::reactive::bind_theme(action, view_model_.dark_mode_subject(), ::reactive::ThemeRole::Text);
    }
}

} // namespace view::widgets
