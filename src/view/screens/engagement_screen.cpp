/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "engagement_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "engagement.h"
#include "loot.h"
#include "report.h"
#include "theme.h"
#include "toast.h"
#include "ui_const.h"

#include <filesystem>

namespace screen {
namespace {

constexpr int32_t kRowName = 0;
constexpr int32_t kRowOperator = 1;
constexpr int32_t kRowScope = 2;
constexpr int32_t kRowAuth = 3;
constexpr int32_t kRowMd = 4;
constexpr int32_t kRowHtml = 5;
constexpr int32_t kRowJson = 6;
constexpr int32_t kRowZip = 7;

} // namespace

EngagementScreen::EngagementScreen(ModuleContext& context) : ModuleScreen(context) {
}

EngagementScreen::~EngagementScreen() = default;

void EngagementScreen::start_module() {
    engagement_ = platform::load_engagement();
    set_state(State::Running, "");
}

bool EngagementScreen::handle_back() {
    if (prompt_box_ && !lv_obj_has_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN)) {
        close_prompt();
        return true;
    }
    return false;
}

void EngagementScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_label_set_text(status_label_, "Engagement & reports");

    list_ = std::make_unique<view::widgets::FocusList>(module_area, view_model(), assets(), group());
    list_->build();
    lv_obj_set_height(list_->root(), 76);
    lv_obj_align(list_->root(), LV_ALIGN_TOP_MID, 0, 14);
    list_->add_row("Engagement name", "", true, view::ICON_FILE_TEXT);
    list_->add_row("Operator", "", true, view::ICON_FILE_TEXT);
    list_->add_row("Scope", "", true, view::ICON_MAP);
    list_->add_row("Authorization note", "", true, view::ICON_LOCK);
    list_->add_row("Report: Markdown", "generate", true, view::ICON_DOWNLOAD);
    list_->add_row("Report: HTML", "generate", true, view::ICON_DOWNLOAD);
    list_->add_row("Report: JSON", "generate", true, view::ICON_DOWNLOAD);
    list_->add_row("Package loot ZIP", "SHA256SUMS", true, view::ICON_DISK);
    list_->set_on_activate([this](int32_t index) { activate(index); });

    prompt_box_ = lv_obj_create(content());
    lv_obj_remove_style_all(prompt_box_);
    lv_obj_set_size(prompt_box_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_pad_all(prompt_box_, 8, 0);
    lv_obj_set_style_bg_opa(prompt_box_, LV_OPA_COVER, 0);
    reactive::bind_theme(prompt_box_, view_model().dark_mode_subject(), reactive::ThemeRole::Surface);

    prompt_label_ = lv_label_create(prompt_box_);
    lv_obj_set_pos(prompt_label_, 4, 4);
    lv_obj_set_width(prompt_label_, 300);
    lv_obj_set_style_text_font(prompt_label_, face, 0);
    reactive::bind_theme(prompt_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    prompt_input_ = lv_textarea_create(prompt_box_);
    lv_obj_set_width(prompt_input_, 296);
    lv_obj_set_height(prompt_input_, 30);
    lv_obj_set_pos(prompt_input_, 4, 24);
    lv_textarea_set_one_line(prompt_input_, true);
    lv_textarea_set_max_length(prompt_input_, 180);
    lv_obj_set_style_text_font(prompt_input_, face, 0);
    lv_obj_add_event_cb(prompt_input_, prompt_ready_cb, LV_EVENT_READY, this);
    lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);

    toast_ = std::make_unique<view::widgets::Toast>(root(), view_model(), assets());
    toast_->build();
    refresh();
    list_->focus_selected();
}

void EngagementScreen::refresh() {
    if (!list_) {
        return;
    }
    list_->set_row_value(kRowName, engagement_.name.empty() ? "Not set" : engagement_.name);
    list_->set_row_value(kRowOperator,
                         engagement_.operator_name.empty() ? "Not set" : engagement_.operator_name);
    list_->set_row_value(kRowScope, engagement_.scope.empty() ? "Not set" : engagement_.scope);
    list_->set_row_value(kRowAuth,
                         engagement_.authorization_note.empty() ? "Not set" : engagement_.authorization_note);
}

void EngagementScreen::activate(int32_t index) {
    if (index <= kRowAuth) {
        prompt_field(index);
        return;
    }
    if (index == kRowMd || index == kRowHtml || index == kRowJson) {
        const platform::ReportFormat format = index == kRowMd     ? platform::ReportFormat::Markdown
                                              : index == kRowHtml ? platform::ReportFormat::Html
                                                                  : platform::ReportFormat::Json;
        std::string error;
        const std::string path = platform::generate_report(format, &error);
        if (path.empty()) {
            if (toast_) {
                toast_->show("Report failed: " + error, view::widgets::ToastTone::Error, 3200);
            }
        }
        else if (toast_) {
            toast_->show("Saved " + std::filesystem::path(path).filename().string(),
                         view::widgets::ToastTone::Success,
                         3200);
        }
        return;
    }
    if (index == kRowZip) {
        std::string helper = assets().resolve("scripts/package_loot.py").string();
        if (!std::filesystem::exists(helper)) {
            helper = "/usr/share/threatmatrix/scripts/package_loot.py";
        }
        std::string out;
        std::string error;
        if (!platform::package_loot_zip(helper, &out, &error)) {
            if (toast_) {
                toast_->show("ZIP failed: " + error, view::widgets::ToastTone::Error, 3200);
            }
        }
        else if (toast_) {
            toast_->show("Saved " + std::filesystem::path(out).filename().string(),
                         view::widgets::ToastTone::Success,
                         3200);
        }
    }
}

void EngagementScreen::prompt_field(int32_t index) {
    prompt_field_ = index;
    if (!prompt_box_ || !prompt_input_) {
        return;
    }
    std::string label = "Engagement name";
    std::string value;
    switch (index) {
    case kRowName:
        value = engagement_.name;
        break;
    case kRowOperator:
        label = "Operator";
        value = engagement_.operator_name;
        break;
    case kRowScope:
        label = "Scope (networks/systems authorized)";
        value = engagement_.scope;
        break;
    case kRowAuth:
        label = "Authorization note";
        value = engagement_.authorization_note;
        break;
    default:
        return;
    }
    lv_label_set_text(prompt_label_, label.c_str());
    lv_textarea_set_text(prompt_input_, value.c_str());
    lv_obj_remove_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
    if (list_) {
        lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    }
    lv_group_focus_obj(prompt_input_);
}

void EngagementScreen::submit_prompt() {
    const std::string value = prompt_input_ ? lv_textarea_get_text(prompt_input_) : "";
    switch (prompt_field_) {
    case kRowName:
        engagement_.name = value;
        break;
    case kRowOperator:
        engagement_.operator_name = value;
        break;
    case kRowScope:
        engagement_.scope = value;
        break;
    case kRowAuth:
        engagement_.authorization_note = value;
        break;
    default:
        break;
    }
    std::string error;
    if (!platform::save_engagement(engagement_, &error)) {
        if (toast_) {
            toast_->show("Not saved: " + error, view::widgets::ToastTone::Error, 3200);
        }
    }
    platform::append_timeline("engagement_updated", prompt_field_ >= 0 ? std::to_string(prompt_field_) : "");
    close_prompt();
    refresh();
}

void EngagementScreen::close_prompt() {
    if (prompt_box_) {
        lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (list_) {
        lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
        list_->focus_selected();
    }
    prompt_field_ = -1;
}

void EngagementScreen::prompt_ready_cb(lv_event_t* event) {
    auto* self = static_cast<EngagementScreen*>(lv_event_get_user_data(event));
    if (self) {
        self->submit_prompt();
    }
}

std::unique_ptr<ModuleScreen> create_engagement_screen(ModuleContext& context) {
    return std::make_unique<EngagementScreen>(context);
}

} // namespace screen
