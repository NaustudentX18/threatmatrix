/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "automation_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "theme.h"
#include "toast.h"
#include "ui_const.h"
#include "user_scripts.h"

#include <filesystem>

namespace screen {

AutomationScreen::AutomationScreen(ModuleContext& context) : ModuleScreen(context) {
}

AutomationScreen::~AutomationScreen() = default;

void AutomationScreen::start_module() {
    config_ = platform::load_automation_config();
    set_state(State::Running, "");
}

bool AutomationScreen::handle_back() {
    if (prompt_box_ && !lv_obj_has_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN)) {
        close_prompt();
        return true;
    }
    return false;
}

void AutomationScreen::build_module(lv_obj_t* module_area) {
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
    lv_obj_set_height(list_->root(), 76);
    lv_obj_align(list_->root(), LV_ALIGN_TOP_MID, 0, 14);
    list_->add_row("Scheduler enabled", "", true, view::ICON_ARROW_CLOCKWISE);
    list_->add_row("Webhook URL", "", true, view::ICON_LINK);
    list_->add_row("Run due payloads now", "trigger", true, view::ICON_BOLT);
    list_->add_row("Send test webhook", "test", true, view::ICON_SERVER);
    list_->set_on_activate([this](int32_t index) { activate(index); });
    list_->set_on_adjust([this](int32_t index, int direction) { adjust(index, direction); });

    prompt_box_ = lv_obj_create(module_area);
    lv_obj_remove_style_all(prompt_box_);
    lv_obj_set_pos(prompt_box_, 0, 12);
    lv_obj_set_size(prompt_box_, LV_PCT(100), 78);
    lv_obj_set_style_pad_all(prompt_box_, 8, 0);
    lv_obj_set_style_bg_opa(prompt_box_, LV_OPA_COVER, 0);
    reactive::bind_theme(prompt_box_, view_model().dark_mode_subject(), reactive::ThemeRole::Surface);
    prompt_label_ = lv_label_create(prompt_box_);
    lv_obj_set_pos(prompt_label_, 4, 2);
    lv_obj_set_width(prompt_label_, 292);
    lv_obj_set_style_text_font(prompt_label_, face, 0);
    reactive::bind_theme(prompt_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_label_set_text(prompt_label_, "Webhook URL:");
    prompt_input_ = lv_textarea_create(prompt_box_);
    lv_obj_set_width(prompt_input_, 292);
    lv_obj_set_height(prompt_input_, 28);
    lv_obj_set_pos(prompt_input_, 4, 18);
    lv_textarea_set_one_line(prompt_input_, true);
    lv_textarea_set_max_length(prompt_input_, 240);
    lv_obj_set_style_text_font(prompt_input_, face, 0);
    lv_obj_add_event_cb(prompt_input_, prompt_ready_cb, LV_EVENT_READY, this);
    lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);

    toast_ = std::make_unique<view::widgets::Toast>(root(), view_model(), assets());
    toast_->build();
    refresh();
    list_->focus_selected();
}

void AutomationScreen::refresh() {
    if (!list_) {
        return;
    }
    list_->set_row_value(0, config_.enabled ? "On" : "Off");
    list_->set_row_value(1, config_.webhook_url.empty() ? "Not set" : config_.webhook_url);
    if (status_label_) {
        int scheduled = 0;
        for (const auto& script : platform::scan_user_scripts(platform::user_scripts_dir())) {
            const auto manifest = platform::load_payload_manifest(script);
            if (manifest.enabled && manifest.schedule_seconds > 0) {
                ++scheduled;
            }
        }
        lv_label_set_text(status_label_, (std::to_string(scheduled) + " scheduled payload(s)").c_str());
    }
}

void AutomationScreen::adjust(int32_t index, int direction) {
    if (index == 0) {
        config_.enabled = direction >= 0;
        std::string error;
        if (!platform::save_automation_config(config_, &error) && toast_) {
            toast_->show("Not saved: " + error, view::widgets::ToastTone::Error, 2800);
        }
        refresh();
    }
}

void AutomationScreen::activate(int32_t index) {
    if (index == 0) {
        config_.enabled = !config_.enabled;
        std::string error;
        if (!platform::save_automation_config(config_, &error) && toast_) {
            toast_->show("Not saved: " + error, view::widgets::ToastTone::Error, 2800);
        }
        refresh();
    }
    else if (index == 1) {
        lv_label_set_text(prompt_label_, "Webhook URL (POST text):");
        lv_textarea_set_text(prompt_input_, config_.webhook_url.c_str());
        lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
        lv_group_focus_obj(prompt_input_);
    }
    else if (index == 2) {
        platform::run_due_scheduled_payloads();
        if (toast_) {
            toast_->show("Due payloads checked (see loot/payloads)", view::widgets::ToastTone::Success, 2800);
        }
    }
    else if (index == 3) {
        std::string error;
        if (platform::send_webhook("Threat Matrix test notification", &error)) {
            if (toast_) {
                toast_->show("Webhook sent", view::widgets::ToastTone::Success, 2400);
            }
        }
        else if (toast_) {
            toast_->show("Webhook failed: " + error, view::widgets::ToastTone::Error, 3200);
        }
    }
}

void AutomationScreen::submit_url() {
    config_.webhook_url = prompt_input_ ? lv_textarea_get_text(prompt_input_) : "";
    std::string error;
    if (!platform::save_automation_config(config_, &error) && toast_) {
        toast_->show("Not saved: " + error, view::widgets::ToastTone::Error, 2800);
    }
    close_prompt();
    refresh();
}

void AutomationScreen::close_prompt() {
    if (prompt_box_) {
        lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (list_) {
        lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
        list_->focus_selected();
    }
}

void AutomationScreen::prompt_ready_cb(lv_event_t* event) {
    auto* self = static_cast<AutomationScreen*>(lv_event_get_user_data(event));
    if (self) {
        self->submit_url();
    }
}

std::unique_ptr<ModuleScreen> create_automation_screen(ModuleContext& context) {
    return std::make_unique<AutomationScreen>(context);
}

} // namespace screen
