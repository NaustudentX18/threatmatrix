/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "focus_list.h"

#include "asset_manager.h"
#include "bindings.h"
#include "theme.h"
#include "ui_const.h"

#include <algorithm>

namespace view::widgets {
namespace {

constexpr int32_t kRowHeight = 22;
constexpr int32_t kRowGap = 2;

lv_group_t* ensure_default_group() {
    lv_group_t* group = lv_group_get_default();
    if (!group) {
        group = lv_group_create();
        lv_group_set_default(group);
    }
    return group;
}

} // namespace

FocusList::FocusList(lv_obj_t* parent,
                     viewmodel::BaseViewModel& view_model,
                     app::AssetManager& assets,
                     lv_group_t* group)
    : BaseWidgets(parent), view_model_(view_model), assets_(assets), group_(group) {
}

FocusList::~FocusList() {
    // Rows are children of core_obj_; remove them from the group before the
    // base destructor deletes the tree.
    for (auto& row : rows_) {
        if (row.object && lv_obj_is_valid(row.object)) {
            lv_group_remove_obj(row.object);
        }
    }
    rows_.clear();
}

void FocusList::build() {
    if (core_obj_ || !parent_) {
        return;
    }

    core_obj_ = lv_obj_create(parent_);
    lv_obj_remove_style_all(core_obj_);
    lv_obj_set_size(core_obj_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(core_obj_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(core_obj_, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(core_obj_, kRowGap, 0);
    lv_obj_set_style_pad_all(core_obj_, 3, 0);
    lv_obj_set_scroll_dir(core_obj_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(core_obj_, LV_SCROLLBAR_MODE_AUTO);
    ::reactive::bind_theme(core_obj_, view_model_.dark_mode_subject(), ::reactive::ThemeRole::Surface);
}

int32_t FocusList::add_row(const std::string& title, const std::string& value, bool enabled,
                           const char* glyph) {
    if (!core_obj_) {
        build();
    }

    Row row;
    row.enabled = enabled;
    row.object = lv_obj_create(core_obj_);
    lv_obj_remove_style_all(row.object);
    lv_obj_set_size(row.object, LV_PCT(100), kRowHeight);
    lv_obj_clear_flag(row.object, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(row.object, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    ::reactive::bind_theme(row.object, view_model_.dark_mode_subject(), ::reactive::ThemeRole::Button);
    ::reactive::bind_theme_focus_border(row.object, view_model_.dark_mode_subject(), view_model_.accent_subject(),
                                        ::reactive::ThemeRole::Button);
    lv_obj_set_style_border_width(row.object, 2, LV_STATE_FOCUSED);

    const lv_font_t* title_font = assets_.load_standard_font(12, app::StandardFontWeight::Regular);
    const lv_font_t* value_font = assets_.load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* title_face = title_font ? title_font : &lv_font_montserrat_12;
    const lv_font_t* value_face = value_font ? value_font : &lv_font_montserrat_10;

    // A fixed one-line height is what makes the dot mode work: without it
    // LVGL grows the label to fit the wrapped text, so a long title wraps
    // into a 22 px row and the second line is clipped.
    // Optional leading glyph rendered with the bundled Phosphor-Fill.ttf.
    // Rows without a glyph keep the title flush left, so existing callers
    // are unaffected.
    if (glyph && glyph[0]) {
        const lv_font_t* icon_font = assets_.load_font("Phosphor-Fill.ttf", 16);
        row.icon = lv_label_create(row.object);
        lv_label_set_text(row.icon, glyph);
        lv_obj_set_style_text_font(row.icon, icon_font ? icon_font : &lv_font_montserrat_16, 0);
        ::reactive::bind_theme_accent_text(row.icon, view_model_.accent_subject());
        lv_obj_align(row.icon, LV_ALIGN_LEFT_MID, 4, 0);
    }

    row.title = lv_label_create(row.object);
    lv_label_set_text(row.title, title.c_str());
    lv_label_set_long_mode(row.title, LV_LABEL_LONG_DOT);
    lv_obj_set_size(row.title, row.icon ? 152 : 176, lv_font_get_line_height(title_face));
    lv_obj_set_style_text_font(row.title, title_face, 0);
    lv_obj_align(row.title, LV_ALIGN_LEFT_MID, row.icon ? 24 : 0, 0);
    ::reactive::bind_theme(row.title, view_model_.dark_mode_subject(), ::reactive::ThemeRole::Text);

    row.value = lv_label_create(row.object);
    lv_label_set_text(row.value, value.c_str());
    lv_label_set_long_mode(row.value, LV_LABEL_LONG_DOT);
    lv_obj_set_size(row.value, 108, lv_font_get_line_height(value_face));
    lv_obj_set_style_text_align(row.value, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_font(row.value, value_face, 0);
    lv_obj_align(row.value, LV_ALIGN_RIGHT_MID, 0, 0);
    ::reactive::bind_theme(row.value, view_model_.dark_mode_subject(), ::reactive::ThemeRole::Text);

    if (enabled) {
        lv_obj_add_flag(row.object, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(row.object, row_key_cb, LV_EVENT_KEY, this);
        lv_obj_add_event_cb(row.object, row_clicked_cb, LV_EVENT_CLICKED, this);
        lv_obj_add_event_cb(row.object, row_focused_cb, LV_EVENT_FOCUSED, this);
    }
    else {
        lv_obj_set_style_opa(row.object, LV_OPA_50, 0);
    }

    rows_.push_back(row);
    const auto index = static_cast<int32_t>(rows_.size()) - 1;
    // Add only the new row to the group. Re-adding every row (remove + add)
    // made LVGL refocus rows while they were being removed, and those FOCUSED
    // events overwrote selected_ with the last removed row's index. Every
    // screen then opened with focus on the wrong row.
    if (enabled) {
        lv_group_add_obj(group_ ? group_ : ensure_default_group(), row.object);
    }
    return index;
}

void FocusList::clear() {
    for (auto& row : rows_) {
        if (row.object && lv_obj_is_valid(row.object)) {
            lv_group_remove_obj(row.object);
            lv_obj_delete(row.object);
        }
    }
    rows_.clear();
    selected_ = 0;
}

void FocusList::set_row_value(int32_t index, const std::string& value) {
    if (index < 0 || index >= static_cast<int32_t>(rows_.size())) {
        return;
    }
    lv_label_set_text(rows_[static_cast<std::size_t>(index)].value, value.c_str());
}

void FocusList::set_row_title(int32_t index, const std::string& title) {
    if (index < 0 || index >= static_cast<int32_t>(rows_.size())) {
        return;
    }
    lv_label_set_text(rows_[static_cast<std::size_t>(index)].title, title.c_str());
}

int32_t FocusList::row_count() const {
    return static_cast<int32_t>(rows_.size());
}

int32_t FocusList::selected() const {
    return selected_;
}

void FocusList::set_selected(int32_t index) {
    if (rows_.empty()) {
        selected_ = 0;
        return;
    }
    selected_ = std::clamp(index, 0, static_cast<int32_t>(rows_.size()) - 1);
}

void FocusList::focus_selected() {
    if (rows_.empty()) {
        return;
    }
    set_selected(selected_);
    auto& row = rows_[static_cast<std::size_t>(selected_)];
    if (row.enabled && lv_obj_is_valid(row.object)) {
        lv_group_focus_obj(row.object);
    }
}

void FocusList::set_on_activate(std::function<void(int32_t)> callback) {
    on_activate_ = std::move(callback);
}

void FocusList::set_on_adjust(std::function<void(int32_t, int)> callback) {
    on_adjust_ = std::move(callback);
}

void FocusList::set_on_selection_changed(std::function<void(int32_t)> callback) {
    on_selection_changed_ = std::move(callback);
}

int32_t FocusList::index_of(const lv_obj_t* object) const {
    for (std::size_t index = 0; index < rows_.size(); ++index) {
        if (rows_[index].object == object) {
            return static_cast<int32_t>(index);
        }
    }
    return -1;
}

void FocusList::row_key_cb(lv_event_t* event) {
    auto* self = static_cast<FocusList*>(lv_event_get_user_data(event));
    if (!self) {
        return;
    }

    const auto* target = lv_event_get_target_obj(event);
    const int32_t index = self->index_of(target);
    if (index < 0) {
        return;
    }

    const uint32_t key = lv_event_get_key(event);
    const int32_t count = self->row_count();
    const auto move_focus = [&](int direction) {
        for (int32_t step = 1; step <= count; ++step) {
            const int32_t candidate = (index + direction * step + count * step) % count;
            auto& row = self->rows_[static_cast<std::size_t>(candidate)];
            if (row.enabled && lv_obj_is_valid(row.object)) {
                lv_group_focus_obj(row.object);
                return;
            }
        }
    };

    switch (key) {
    case LV_KEY_UP:
        move_focus(-1);
        break;
    case LV_KEY_DOWN:
        move_focus(1);
        break;
    case LV_KEY_LEFT:
        if (self->on_adjust_) {
            self->on_adjust_(index, -1);
        }
        break;
    case LV_KEY_RIGHT:
        if (self->on_adjust_) {
            self->on_adjust_(index, 1);
        }
        break;
    default:
        break;
    }
}

void FocusList::row_clicked_cb(lv_event_t* event) {
    auto* self = static_cast<FocusList*>(lv_event_get_user_data(event));
    if (!self) {
        return;
    }
    const int32_t index = self->index_of(lv_event_get_target_obj(event));
    if (index >= 0 && self->on_activate_) {
        self->on_activate_(index);
    }
}

void FocusList::row_focused_cb(lv_event_t* event) {
    auto* self = static_cast<FocusList*>(lv_event_get_user_data(event));
    if (!self) {
        return;
    }
    const int32_t index = self->index_of(lv_event_get_target_obj(event));
    if (index < 0 || index == self->selected_) {
        return;
    }
    self->selected_ = index;
    if (self->on_selection_changed_) {
        self->on_selection_changed_(index);
    }
}

} // namespace view::widgets
