/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "navbar.h"

#include "asset_manager.h"
#include "bindings.h"
#include "theme.h"

namespace view::widgets {
namespace {

constexpr int32_t kKeyWidth = 44;
constexpr int32_t kActionWidth = 52;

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
    reactive::bind_theme(core_obj_, view_model_.dark_mode_subject(), reactive::ThemeRole::Bar);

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

    const lv_font_t* key_font = assets_.load_standard_font(10);
    const lv_font_t* action_font = assets_.load_standard_font(10, app::StandardFontWeight::Regular);

    for (const auto& hint : hints_) {
        auto* item = lv_obj_create(hints_row_);
        lv_obj_remove_style_all(item);
        lv_obj_set_size(item, kKeyWidth + kActionWidth, LV_PCT(100));
        lv_obj_set_flex_flow(item, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_clear_flag(item, LV_OBJ_FLAG_SCROLLABLE);

        auto* key = lv_label_create(item);
        lv_label_set_text(key, hint.key.c_str());
        lv_obj_set_width(key, kKeyWidth);
        lv_obj_set_style_text_font(key, key_font ? key_font : &lv_font_montserrat_10, 0);
        lv_obj_set_style_text_align(key, LV_TEXT_ALIGN_RIGHT, 0);
        reactive::bind_theme(key, view_model_.dark_mode_subject(), reactive::ThemeRole::Text);

        auto* action = lv_label_create(item);
        lv_label_set_text(action, hint.action.c_str());
        lv_label_set_long_mode(action, LV_LABEL_LONG_DOT);
        lv_obj_set_width(action, kActionWidth - 6);
        lv_obj_set_style_text_font(action, action_font ? action_font : &lv_font_montserrat_10, 0);
        reactive::bind_theme(action, view_model_.dark_mode_subject(), reactive::ThemeRole::Text);
    }
}

} // namespace view::widgets
