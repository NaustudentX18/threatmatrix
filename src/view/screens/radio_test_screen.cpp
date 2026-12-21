/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "radio_test_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "capabilities.h"
#include "theme.h"
#include "ui_const.h"

namespace screen {

RadioTestScreen::RadioTestScreen(ModuleContext& context) : ModuleScreen(context) {
}

void RadioTestScreen::start_module() {
    platform::capability_monitor().refresh();
    set_state(State::Running, "");
}

void RadioTestScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    list_ = std::make_unique<view::widgets::FocusList>(module_area, view_model(), assets(), group());
    list_->build();
    lv_obj_set_height(list_->root(), 60);
    lv_obj_align(list_->root(), LV_ALIGN_TOP_MID, 0, 14);
    list_->set_on_activate([this](int32_t) { refresh(); });
    list_->set_on_adjust([this](int32_t, int) { refresh(); });
    list_->set_on_selection_changed([this](int32_t index) {
        if (!detail_label_) {
            return;
        }
        if (index < 0 || static_cast<std::size_t>(index) >= platform::kCapabilityCount) {
            lv_label_set_text(detail_label_, "");
            return;
        }
        const auto capability = static_cast<platform::Capability>(index);
        const auto& status = platform::capability_monitor().status(capability);
        std::string text = status.detail;
        if (text.empty()) {
            text = status.available ? "ready" : "missing";
        }
        lv_label_set_text(detail_label_, text.c_str());
    });

    detail_label_ = lv_label_create(module_area);
    lv_obj_set_pos(detail_label_, 4, 76);
    lv_obj_set_size(detail_label_, 312, 26);
    lv_label_set_long_mode(detail_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(detail_label_, face, 0);
    reactive::bind_theme(detail_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    refresh();
}

void RadioTestScreen::refresh() {
    if (!list_) {
        return;
    }
    platform::capability_monitor().refresh();
    const int32_t previous = list_->selected();
    list_->clear();
    int32_t available_count = 0;
    for (std::size_t index = 0; index < platform::kCapabilityCount; ++index) {
        const auto capability = static_cast<platform::Capability>(index);
        const auto& status = platform::capability_monitor().status(capability);
        if (status.available) {
            ++available_count;
        }
        const int32_t row = list_->add_row(platform::capability_label(capability),
                                           status.available ? "available" : "missing",
                                           true,
                                           status.available ? view::ICON_SHIELD : view::ICON_INFO_CIRCLE);
        list_->set_row_value_tone(row,
                                  status.available ? view::widgets::FocusList::RowTone::Success
                                                   : view::widgets::FocusList::RowTone::Muted);
    }
    list_->set_selected(previous);
    list_->focus_selected();
    if (status_label_) {
        const std::string text = std::to_string(available_count) + "/" +
                                 std::to_string(platform::kCapabilityCount) +
                                 " capabilities available (ENTER re-probe)";
        lv_label_set_text(status_label_, text.c_str());
    }
    if (detail_label_ && previous >= 0 && static_cast<std::size_t>(previous) < platform::kCapabilityCount) {
        const auto& status =
            platform::capability_monitor().status(static_cast<platform::Capability>(previous));
        lv_label_set_text(detail_label_, status.detail.c_str());
    }
}

std::unique_ptr<ModuleScreen> create_radio_test_screen(ModuleContext& context) {
    return std::make_unique<RadioTestScreen>(context);
}

} // namespace screen
