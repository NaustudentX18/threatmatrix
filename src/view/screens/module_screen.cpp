/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "module_screen.h"

#include "asset_manager.h"
#include "i18n.h"
#include "bindings.h"
#include "capabilities.h"
#include "theme.h"
#include "ui_const.h"

namespace screen {
namespace {

const char* state_title(ModuleScreen::State state) {
    switch (state) {
    case ModuleScreen::State::Unavailable:
        return "NOT AVAILABLE";
    case ModuleScreen::State::Confirming:
        return "AUTHORIZED USE ONLY";
    case ModuleScreen::State::Starting:
        return "STARTING";
    case ModuleScreen::State::Running:
        return "RUNNING";
    case ModuleScreen::State::Failed:
        return "FAILED";
    }
    return "";
}

} // namespace

ModuleScreen::ModuleScreen(ModuleContext& context)
    : BaseScreen(context.view_model, context.assets), context_(context) {
    init();
}

void ModuleScreen::build_content(lv_obj_t* content) {
    // Empty on purpose: the status/module UI is built by render_state(),
    // which set_state() calls from begin() on on_open(). BaseScreen::init()
    // (invoked by this class's ctor) only needs the override to exist.
    (void)content;
}

void ModuleScreen::on_open() {
    begin();
}

void ModuleScreen::on_close() {
    if (stopped_) {
        return;
    }
    stopped_ = true;
    stop_module();
}

void ModuleScreen::begin() {
    const auto& descriptor = context_.descriptor;
    platform::capability_monitor().invalidate();
    const auto& status = platform::capability_monitor().status(descriptor.gate);

    if (!status.available) {
        set_state(State::Unavailable,
                  std::string(platform::capability_label(descriptor.gate)) + " not detected. " +
                      status.detail + " Requires: " + platform::capability_requirement(descriptor.gate) +
                      ".");
        return;
    }

    if (descriptor.active) {
        set_state(State::Confirming,
                  "This module transmits or changes radio/device state. Press ENTER to confirm you "
                  "own or are authorized to test the systems in range. ESC cancels.");
        return;
    }

    confirm_and_start();
}

void ModuleScreen::confirm_and_start() {
    set_state(State::Starting, "Setting up.");
    if (started_) {
        return;
    }
    started_ = true;
    start_module();
    if (state_ == State::Starting) {
        set_state(State::Failed, "The module did not report a state after setup.");
    }
}

void ModuleScreen::set_state(State state, const std::string& detail) {
    state_ = state;
    detail_ = detail;
    render_state();
}

ModuleScreen::State ModuleScreen::state() const {
    return state_;
}

view::widgets::HelpContent ModuleScreen::help_content() const {
    auto content = BaseScreen::help_content();
    content.title = context_.descriptor.title;
    return content;
}

ModuleContext& ModuleScreen::context() {
    return context_;
}

void ModuleScreen::render_state() {
    if (!content()) {
        return;
    }

    if (!status_box_) {
        status_box_ = lv_obj_create(content());
        lv_obj_remove_style_all(status_box_);
        lv_obj_set_size(status_box_, LV_PCT(100), LV_PCT(100));
        lv_obj_set_flex_flow(status_box_, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(status_box_, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        lv_obj_set_style_pad_all(status_box_, 12, 0);
        lv_obj_set_style_pad_row(status_box_, 5, 0);
        lv_obj_clear_flag(status_box_, LV_OBJ_FLAG_SCROLLABLE);
        reactive::bind_theme(status_box_, view_model().dark_mode_subject(), reactive::ThemeRole::Card);

        const lv_font_t* title_font = assets().load_standard_font(14);
        status_title_ = lv_label_create(status_box_);
        lv_obj_set_style_text_font(status_title_, title_font ? title_font : &lv_font_montserrat_14, 0);
        reactive::bind_theme(status_title_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
        reactive::bind_theme_accent_text(status_title_, view_model().accent_subject());

        const lv_font_t* detail_font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
        status_detail_ = lv_label_create(status_box_);
        lv_label_set_long_mode(status_detail_, LV_LABEL_LONG_WRAP);
        lv_obj_set_width(status_detail_, LV_PCT(100));
        lv_obj_set_style_text_font(status_detail_, detail_font ? detail_font : &lv_font_montserrat_10, 0);
        reactive::bind_theme(status_detail_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

        module_area_ = lv_obj_create(content());
        lv_obj_remove_style_all(module_area_);
        lv_obj_set_size(module_area_, LV_PCT(100), LV_PCT(100));
        lv_obj_clear_flag(module_area_, LV_OBJ_FLAG_SCROLLABLE);
    }

    set_title(context_.descriptor.title);

    const bool running = state_ == State::Running;
    if (running) {
        hide_confirmation();
        lv_obj_add_flag(status_box_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(module_area_, LV_OBJ_FLAG_HIDDEN);
        if (!module_built_) {
            module_built_ = true;
            build_module(module_area_);
        }
        set_nav_hints({
            {"ESC", "Stop"},
            {"HOLD ESC", "Exit"},
        });
        return;
    }

    lv_obj_remove_flag(status_box_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(module_area_, LV_OBJ_FLAG_HIDDEN);
    const std::string state_text = app::i18n::tr(state_title(state_));
    lv_label_set_text(status_title_, state_text.c_str());
    lv_label_set_text(status_detail_, detail_.c_str());

    if (state_ == State::Confirming) {
        show_confirmation();
    }
    else {
        hide_confirmation();
    }

    set_nav_hints({
        {"ESC", state_ == State::Confirming ? "Cancel" : "Back"},
        {"HOLD ESC", "Exit"},
    });
}

void ModuleScreen::show_confirmation() {
    if (!confirm_row_) {
        confirm_row_ = lv_obj_create(status_box_);
        lv_obj_remove_style_all(confirm_row_);
        lv_obj_set_size(confirm_row_, LV_PCT(100), 26);
        lv_obj_add_flag(confirm_row_, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_clear_flag(confirm_row_, LV_OBJ_FLAG_SCROLLABLE);
        reactive::bind_theme(confirm_row_, view_model().dark_mode_subject(), reactive::ThemeRole::Button);
        reactive::bind_theme_focus_border(confirm_row_,
                                          view_model().dark_mode_subject(),
                                          view_model().accent_subject(),
                                          reactive::ThemeRole::Button);
        lv_obj_set_style_border_width(confirm_row_, 2, LV_STATE_FOCUSED);
        lv_obj_add_event_cb(confirm_row_, confirm_clicked_cb, LV_EVENT_CLICKED, this);

        const lv_font_t* font = assets().load_standard_font(12);
        auto* label = lv_label_create(confirm_row_);
        lv_label_set_text(label, "ENTER   I am authorized");
        lv_obj_set_style_text_font(label, font ? font : &lv_font_montserrat_12, 0);
        lv_obj_center(label);
        reactive::bind_theme(label, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    }

    lv_obj_remove_flag(confirm_row_, LV_OBJ_FLAG_HIDDEN);
    if (!confirm_registered_ && group()) {
        lv_group_add_obj(group(), confirm_row_);
        confirm_registered_ = true;
    }
    if (confirm_registered_) {
        lv_group_focus_obj(confirm_row_);
    }
}

void ModuleScreen::hide_confirmation() {
    if (!confirm_row_) {
        return;
    }
    if (confirm_registered_) {
        lv_group_remove_obj(confirm_row_);
        confirm_registered_ = false;
    }
    lv_obj_add_flag(confirm_row_, LV_OBJ_FLAG_HIDDEN);
}

void ModuleScreen::confirm_clicked_cb(lv_event_t* event) {
    auto* self = static_cast<ModuleScreen*>(lv_event_get_user_data(event));
    if (self && self->state_ == State::Confirming) {
        self->hide_confirmation();
        self->confirm_and_start();
    }
}

} // namespace screen
