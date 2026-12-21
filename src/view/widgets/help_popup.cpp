/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "help_popup.h"

#include "asset_manager.h"
#include "bindings.h"
#include "theme.h"

namespace view::widgets {
namespace {

constexpr std::size_t kMaxRows = 6;

} // namespace

HelpPopup::HelpPopup(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseWidgets(parent), view_model_(view_model), assets_(assets) {
}

void HelpPopup::build() {
    if (core_obj_ || !parent_) {
        return;
    }

    core_obj_ = lv_obj_create(parent_);
    lv_obj_remove_style_all(core_obj_);
    lv_obj_set_size(core_obj_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(core_obj_, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(core_obj_, LV_OPA_50, 0);
    lv_obj_add_flag(core_obj_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(core_obj_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(core_obj_, backdrop_clicked_cb, LV_EVENT_CLICKED, this);

    panel_ = lv_obj_create(core_obj_);
    lv_obj_remove_style_all(panel_);
    lv_obj_set_size(panel_, 292, 146);
    lv_obj_center(panel_);
    lv_obj_set_style_radius(panel_, 8, 0);
    lv_obj_set_style_bg_opa(panel_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(panel_, 1, 0);
    lv_obj_set_style_shadow_width(panel_, 14, 0);
    lv_obj_set_style_shadow_opa(panel_, LV_OPA_20, 0);
    lv_obj_set_style_pad_all(panel_, 0, 0);
    lv_obj_clear_flag(panel_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(panel_, LV_OBJ_FLAG_CLICKABLE);

    auto* accent_line = lv_obj_create(panel_);
    lv_obj_remove_style_all(accent_line);
    lv_obj_set_size(accent_line, LV_PCT(100), 2);
    lv_obj_align(accent_line, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_clear_flag(accent_line, LV_OBJ_FLAG_SCROLLABLE);
    ::reactive::bind_theme_accent_bg(accent_line, view_model_.accent_subject());

    title_ = lv_label_create(panel_);
    lv_label_set_text(title_, "Keyboard");
    auto* title_font = assets_.load_standard_font(14);
    lv_obj_set_style_text_font(title_, title_font ? title_font : &lv_font_montserrat_14, 0);
    lv_obj_align(title_, LV_ALIGN_TOP_LEFT, 12, 9);

    rows_container_ = lv_obj_create(panel_);
    lv_obj_remove_style_all(rows_container_);
    lv_obj_set_size(rows_container_, 268, 88);
    lv_obj_align(rows_container_, LV_ALIGN_TOP_MID, 0, 33);
    lv_obj_set_flex_flow(rows_container_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(rows_container_, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(rows_container_, 1, 0);
    lv_obj_clear_flag(rows_container_, LV_OBJ_FLAG_SCROLLABLE);

    footer_ = lv_label_create(panel_);
    lv_label_set_text(footer_, "HELP / ESC  Close   PRSC  Screenshot");
    lv_label_set_long_mode(footer_, LV_LABEL_LONG_CLIP);
    auto* footer_font = assets_.load_standard_font(10);
    lv_obj_set_style_text_font(footer_, footer_font ? footer_font : &lv_font_montserrat_10, 0);
    lv_obj_set_style_text_align(footer_, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_size(footer_, LV_SIZE_CONTENT, 12);
    lv_obj_align(footer_, LV_ALIGN_BOTTOM_LEFT, 12, -7);

    lv_subject_add_observer_obj(view_model_.dark_mode_subject(), theme_observer_cb, core_obj_, this);
    apply_theme();
    hide();
}

void HelpPopup::show(const HelpContent& content) {
    if (!core_obj_) {
        build();
    }
    if (!core_obj_) {
        return;
    }

    lv_label_set_text(title_, content.title.empty() ? "Keyboard" : content.title.c_str());
    lv_obj_clean(rows_container_);

    const lv_font_t* key_font = assets_.load_standard_font(10);
    const lv_font_t* action_font = assets_.load_standard_font(11, app::StandardFontWeight::Regular);

    std::size_t rendered = 0;
    for (const auto& help_row : content.rows) {
        if (rendered >= kMaxRows) {
            break;
        }
        ++rendered;

        auto* row = lv_obj_create(rows_container_);
        lv_obj_remove_style_all(row);
        lv_obj_set_size(row, LV_PCT(100), 14);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);

        auto* key = lv_label_create(row);
        lv_label_set_text(key, help_row.key.c_str());
        lv_obj_set_width(key, 96);
        lv_obj_set_style_text_font(key, key_font ? key_font : &lv_font_montserrat_10, 0);
        lv_obj_set_style_text_align(key, LV_TEXT_ALIGN_LEFT, 0);
        lv_obj_align(key, LV_ALIGN_LEFT_MID, 0, 0);

        auto* action = lv_label_create(row);
        lv_label_set_text(action, help_row.action.c_str());
        lv_label_set_long_mode(action, LV_LABEL_LONG_DOT);
        lv_obj_set_width(action, 168);
        lv_obj_set_style_text_font(action, action_font ? action_font : &lv_font_montserrat_12, 0);
        lv_obj_align(action, LV_ALIGN_RIGHT_MID, 0, 0);
    }

    apply_theme();
    lv_obj_remove_flag(core_obj_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(core_obj_);

    // Take keyboard focus so keys cannot reach the screen underneath.
    if (lv_group_t* group = lv_group_get_default()) {
        previous_focus_ = lv_group_get_focused(group);
        lv_group_add_obj(group, core_obj_);
        lv_group_focus_obj(core_obj_);
    }
}

void HelpPopup::hide() {
    if (!core_obj_) {
        return;
    }

    if (lv_group_t* group = lv_group_get_default()) {
        lv_group_remove_obj(core_obj_);
        if (previous_focus_ && lv_obj_is_valid(previous_focus_)) {
            lv_group_focus_obj(previous_focus_);
        }
    }
    previous_focus_ = nullptr;

    lv_obj_add_flag(core_obj_, LV_OBJ_FLAG_HIDDEN);
}

bool HelpPopup::visible() const {
    return core_obj_ && !lv_obj_has_flag(core_obj_, LV_OBJ_FLAG_HIDDEN);
}

void HelpPopup::apply_theme() {
    if (!core_obj_) {
        return;
    }
    const auto colors = view::palette(view_model_.is_dark_mode());
    lv_obj_set_style_bg_color(panel_, colors.surface, 0);
    lv_obj_set_style_border_color(panel_, colors.border, 0);
    lv_obj_set_style_text_color(panel_, colors.text, 0);
}

void HelpPopup::backdrop_clicked_cb(lv_event_t* event) {
    auto* popup = static_cast<HelpPopup*>(lv_event_get_user_data(event));
    if (popup) {
        popup->hide();
    }
}

void HelpPopup::theme_observer_cb(lv_observer_t* observer, lv_subject_t*) {
    auto* popup = static_cast<HelpPopup*>(lv_observer_get_user_data(observer));
    if (popup) {
        popup->apply_theme();
    }
}

} // namespace view::widgets
