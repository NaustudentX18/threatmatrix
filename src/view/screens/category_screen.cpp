/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "category_screen.h"

#include "asset_manager.h"
#include "i18n.h"
#include "bindings.h"
#include "capabilities.h"
#include "module_registry.h"
#include "theme.h"
#include "ui_const.h"

namespace screen {
namespace {

struct GateTag {
    const char* text;
    view::widgets::FocusList::RowTone tone;
};

GateTag gate_tag(const model::ModuleDescriptor& module) {
    if (module.active) {
        return {"active", view::widgets::FocusList::RowTone::Warning};
    }
    if (platform::capability_monitor().available(module.gate)) {
        return {"ready", view::widgets::FocusList::RowTone::Success};
    }
    return {"unavailable", view::widgets::FocusList::RowTone::Muted};
}

} // namespace

CategoryScreen::CategoryScreen(ShellContext& context, std::size_t category_index)
    : BaseScreen(context.view_model, context.assets), context_(context), category_index_(category_index) {
    init();
}

void CategoryScreen::build_content(lv_obj_t* content) {
    const auto& categories = model::module_catalog();
    if (category_index_ >= categories.size()) {
        set_title("Category");
        return;
    }
    const auto& category = categories[category_index_];

    set_title(category.title);
    set_nav_hints({
        {"F/X", "Move"},
        {"ENTER", "Open"},
        {"ESC", "Back"},
    });

    // Type-to-filter: a focused one-line text area above the list. Typing
    // narrows the list live; ENTER hands focus to the filtered list so the
    // F/X/Z/C + ENTER driving still works; ESC clears the filter first.
    filter_ta_ = lv_textarea_create(content);
    lv_obj_set_width(filter_ta_, LV_PCT(100));
    lv_obj_set_height(filter_ta_, 28);
    lv_textarea_set_one_line(filter_ta_, true);
    lv_textarea_set_placeholder_text(filter_ta_, app::i18n::tr("filter").c_str());
    // The default theme's vertical padding exceeds the 28 px row once the
    // one-line font is laid out, which clips the typed filter text away.
    const lv_font_t* filter_font = assets().load_standard_font(12, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(filter_ta_, filter_font ? filter_font : &lv_font_montserrat_12, 0);
    lv_obj_set_style_pad_top(filter_ta_, 3, 0);
    lv_obj_set_style_pad_bottom(filter_ta_, 3, 0);
    lv_obj_set_style_pad_left(filter_ta_, 10, 0);
    lv_obj_set_style_pad_right(filter_ta_, 10, 0);
    reactive::bind_theme(filter_ta_, view_model().dark_mode_subject(), reactive::ThemeRole::Card);
    lv_obj_add_event_cb(filter_ta_, filter_changed_cb, LV_EVENT_VALUE_CHANGED, this);
    lv_obj_add_event_cb(filter_ta_, filter_ready_cb, LV_EVENT_READY, this);
    lv_group_add_obj(group(), filter_ta_);

    // Hotplug: re-probe the gates when the list is opened.
    platform::capability_monitor().invalidate();

    list_ = std::make_unique<view::widgets::FocusList>(content, view_model(), assets(), group());
    list_->build();
    // The filter field occupies the top 28 px; without this the list's
    // full-size background is drawn over it and the typed filter is invisible.
    lv_obj_set_height(list_->root(), view::kContentHeight - 28);
    lv_obj_align(list_->root(), LV_ALIGN_TOP_MID, 0, 28);
    list_->set_on_activate([this](int32_t index) {
        if (index < 0 || static_cast<std::size_t>(index) >= row_module_index_.size()) {
            return;
        }
        context_.navigator.push_module(category_index_, row_module_index_[static_cast<std::size_t>(index)]);
    });

    rebuild_list();
    // The filter text area starts focused so typing filters immediately.
    lv_group_focus_obj(filter_ta_);
}

void CategoryScreen::rebuild_list() {
    const auto& categories = model::module_catalog();
    list_->clear();
    row_module_index_.clear();
    if (category_index_ >= categories.size()) {
        return;
    }
    const auto& category = categories[category_index_];
    for (std::size_t i = 0; i < category.modules.size(); ++i) {
        const auto& module = category.modules[i];
        if (!module_matches_filter(module, filter_)) {
            continue;
        }
        const GateTag tag = gate_tag(module);
        const std::string tag_text = app::i18n::tr(tag.text);
        const int32_t row = list_->add_row(app::i18n::tr(module.title), tag_text, true, module.glyph);
        list_->set_row_value_tone(row, tag.tone);
        row_module_index_.push_back(i);
    }
}

void CategoryScreen::filter_changed_cb(lv_event_t* event) {
    auto* self = static_cast<CategoryScreen*>(lv_event_get_user_data(event));
    auto* ta = static_cast<lv_obj_t*>(lv_event_get_target(event));
    self->filter_ = lv_textarea_get_text(ta);
    self->rebuild_list();
}

void CategoryScreen::filter_ready_cb(lv_event_t* event) {
    (void)event;
    // ENTER on the filter hands focus to the filtered list.
    auto* self = static_cast<CategoryScreen*>(lv_event_get_user_data(event));
    self->list_->focus_selected();
}

bool CategoryScreen::handle_back() {
    // ESC first clears a non-empty filter (and refocuses typing), then pops.
    if (filter_ta_ != nullptr && !filter_.empty()) {
        filter_.clear();
        lv_textarea_set_text(filter_ta_, "");
        rebuild_list();
        lv_group_focus_obj(filter_ta_);
        return true;
    }
    return false;
}

void CategoryScreen::on_resume() {
    if (list_) {
        list_->focus_selected();
    }
}

} // namespace screen