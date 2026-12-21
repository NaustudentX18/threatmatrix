/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "payload_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "scheduler.h"
#include "theme.h"
#include "toast.h"
#include "ui_const.h"
#include "user_scripts.h"

#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <sys/stat.h>

namespace screen {

PayloadScreen::PayloadScreen(ModuleContext& context) : ModuleScreen(context) {
}

PayloadScreen::~PayloadScreen() {
    stop_module();
}

void PayloadScreen::start_module() {
    load_scripts();
    set_state(State::Running, "");
}

void PayloadScreen::stop_module() {
    runner_.stop();
}

void PayloadScreen::load_scripts() {
    scripts_ = platform::scan_user_scripts(platform::user_scripts_dir());
}

bool PayloadScreen::handle_back() {
    switch (view_) {
    case View::Editor:
        close_editor();
        open_form();
        return true;
    case View::Output:
        runner_.stop();
        open_form();
        return true;
    case View::Prompt:
        close_prompt();
        return true;
    case View::Form:
        show_list();
        return true;
    case View::List:
    default:
        return false;
    }
}

void PayloadScreen::build_module(lv_obj_t* module_area) {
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
    list_->set_on_activate([this](int32_t index) { activate(index); });

    text_box_ = lv_obj_create(module_area);
    lv_obj_remove_style_all(text_box_);
    lv_obj_set_pos(text_box_, 2, 14);
    lv_obj_set_size(text_box_, 316, 78);
    lv_obj_set_style_pad_all(text_box_, 2, 0);
    lv_obj_set_scroll_dir(text_box_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(text_box_, LV_SCROLLBAR_MODE_AUTO);
    text_label_ = lv_label_create(text_box_);
    lv_label_set_long_mode(text_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(text_label_, LV_PCT(100));
    lv_obj_set_style_text_font(text_label_, face, 0);
    reactive::bind_theme(text_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    editor_ta_ = lv_textarea_create(module_area);
    lv_obj_set_pos(editor_ta_, 2, 14);
    lv_obj_set_size(editor_ta_, 316, 78);
    lv_obj_set_style_text_font(editor_ta_, face, 0);
    lv_textarea_set_placeholder_text(editor_ta_, "script / manifest");
    lv_obj_add_event_cb(editor_ta_, editor_changed_cb, LV_EVENT_VALUE_CHANGED, this);
    lv_obj_add_flag(editor_ta_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(text_box_, LV_OBJ_FLAG_HIDDEN);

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
    prompt_input_ = lv_textarea_create(prompt_box_);
    lv_obj_set_width(prompt_input_, 292);
    lv_obj_set_height(prompt_input_, 28);
    lv_obj_set_pos(prompt_input_, 4, 18);
    lv_textarea_set_one_line(prompt_input_, true);
    lv_textarea_set_max_length(prompt_input_, 200);
    lv_obj_set_style_text_font(prompt_input_, face, 0);
    lv_obj_add_event_cb(prompt_input_, prompt_ready_cb, LV_EVENT_READY, this);
    lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);

    toast_ = std::make_unique<view::widgets::Toast>(root(), view_model(), assets());
    toast_->build();
    show_list();
}

void PayloadScreen::show_list() {
    view_ = View::List;
    load_scripts();
    if (text_box_) {
        lv_obj_add_flag(text_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (editor_ta_) {
        lv_obj_add_flag(editor_ta_, LV_OBJ_FLAG_HIDDEN);
    }
    if (prompt_box_) {
        lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (!list_) {
        return;
    }
    lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    list_->clear();
    for (const auto& script : scripts_) {
        const std::string name = std::filesystem::path(script).filename().string();
        const model::PayloadManifest manifest = platform::load_payload_manifest(script);
        std::string value = manifest.description.empty() ? "script" : manifest.description;
        if (!manifest.args.empty()) {
            value += " (" + std::to_string(manifest.args.size()) + " args)";
        }
        if (manifest.enabled && manifest.schedule_seconds > 0) {
            value += " [scheduled " + std::to_string(manifest.schedule_seconds) + "s]";
        }
        list_->add_row(name, value, true, view::ICON_TERMINAL);
    }
    list_->add_row("New payload...", "create template", true, view::ICON_PLUS);
    if (status_label_) {
        lv_label_set_text(status_label_, (std::to_string(scripts_.size()) + " payloads").c_str());
    }
    list_->focus_selected();
}

void PayloadScreen::open_form() {
    view_ = View::Form;
    if (!list_) {
        return;
    }
    if (selected_script_ >= scripts_.size()) {
        show_list();
        return;
    }
    manifest_ = platform::load_payload_manifest(scripts_[selected_script_]);
    lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    if (text_box_) {
        lv_obj_add_flag(text_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (editor_ta_) {
        lv_obj_add_flag(editor_ta_, LV_OBJ_FLAG_HIDDEN);
    }
    list_->clear();
    for (const auto& arg : manifest_.args) {
        const auto it = values_.find(arg.name);
        std::string value = it != values_.end() ? it->second : arg.default_value;
        if (value.empty()) {
            value = arg.required ? "required" : "(empty)";
        }
        list_->add_row(arg.label.empty() ? arg.name : arg.label, value, true, view::ICON_FILE_TEXT);
    }
    list_->add_row("Run payload", manifest_.needs_root ? "root" : "user", true, view::ICON_BOLT);
    list_->add_row("Edit script", "autosave", true, view::ICON_TERMINAL);
    list_->add_row("Edit manifest", "autosave", true, view::ICON_FILE_TEXT);
    list_->add_row("< Back", "", true, view::ICON_SQUARE_ARROW_LEFT);
    if (status_label_) {
        const std::string name = std::filesystem::path(scripts_[selected_script_]).filename().string();
        lv_label_set_text(status_label_, name.c_str());
    }
    list_->focus_selected();
}

void PayloadScreen::open_editor(const std::string& path, bool script) {
    std::ifstream input(path, std::ios::binary);
    std::ostringstream buffer;
    buffer << input.rdbuf();
    editor_path_ = path;
    editor_is_script_ = script;
    view_ = View::Editor;
    if (list_) {
        lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    }
    if (text_box_) {
        lv_obj_add_flag(text_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (editor_ta_) {
        lv_textarea_set_text(editor_ta_, buffer.str().c_str());
        lv_obj_remove_flag(editor_ta_, LV_OBJ_FLAG_HIDDEN);
        lv_group_focus_obj(editor_ta_);
    }
    if (status_label_) {
        lv_label_set_text(status_label_,
                          script ? "Editing script (autosave, ESC done)"
                                 : "Editing manifest (autosave, ESC done)");
    }
}

void PayloadScreen::close_editor() {
    save_editor_text();
    if (editor_ta_) {
        lv_obj_add_flag(editor_ta_, LV_OBJ_FLAG_HIDDEN);
    }
    editor_path_.clear();
}

void PayloadScreen::save_editor_text() {
    if (editor_path_.empty() || !editor_ta_) {
        return;
    }
    const std::string text = lv_textarea_get_text(editor_ta_);
    std::ofstream output(editor_path_, std::ios::binary | std::ios::trunc);
    if (!output) {
        return;
    }
    output << text;
    output.close();
    ::chmod(editor_path_.c_str(), editor_is_script_ ? 0755 : 0600);
}

void PayloadScreen::open_prompt(PromptKind kind, const std::string& label, const std::string& value) {
    prompt_kind_ = kind;
    view_ = View::Prompt;
    if (!prompt_box_ || !prompt_input_) {
        return;
    }
    lv_label_set_text(prompt_label_, label.c_str());
    lv_textarea_set_text(prompt_input_, value.c_str());
    lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
    lv_group_focus_obj(prompt_input_);
}

void PayloadScreen::close_prompt() {
    if (prompt_box_) {
        lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (list_) {
        lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
        list_->focus_selected();
    }
    prompt_kind_ = PromptKind::None;
}

void PayloadScreen::submit_prompt() {
    const std::string text = prompt_input_ ? lv_textarea_get_text(prompt_input_) : "";
    const PromptKind kind = prompt_kind_;
    const int32_t arg_index = prompt_arg_;
    close_prompt();
    if (kind == PromptKind::ArgValue && arg_index >= 0 &&
        static_cast<size_t>(arg_index) < manifest_.args.size()) {
        values_[manifest_.args[static_cast<size_t>(arg_index)].name] = text;
        open_form();
    }
    else if (kind == PromptKind::NewName) {
        bool valid = !text.empty() && text != "." && text != "..";
        for (char ch : text) {
            if (!(std::isalnum(static_cast<unsigned char>(ch)) || ch == '_' || ch == '-' || ch == '.')) {
                valid = false;
            }
        }
        if (!valid) {
            if (toast_) {
                toast_->show("Use letters, digits, _ . -", view::widgets::ToastTone::Warning, 2600);
            }
            show_list();
            return;
        }
        const std::string script = (std::filesystem::path(platform::user_scripts_dir()) / text).string();
        std::error_code ec;
        std::filesystem::create_directories(platform::user_scripts_dir(), ec);
        if (std::filesystem::exists(script, ec)) {
            if (toast_) {
                toast_->show("Payload already exists", view::widgets::ToastTone::Warning, 2400);
            }
            show_list();
            return;
        }
        {
            std::ofstream out(script, std::ios::binary | std::ios::trunc);
            out << "#!/bin/sh\n# Threat Matrix user payload: " << text << "\n"
                << "echo \"hello from " << text << " $*\"\n";
        }
        ::chmod(script.c_str(), 0755);
        model::PayloadManifest manifest;
        manifest.description = "User payload.";
        platform::save_payload_manifest(script, manifest);
        show_list();
    }
}

void PayloadScreen::activate(int32_t index) {
    if (view_ == View::List) {
        if (index < 0) {
            return;
        }
        if (static_cast<size_t>(index) == scripts_.size()) {
            open_prompt(PromptKind::NewName, "New payload name:", "");
            return;
        }
        if (static_cast<size_t>(index) < scripts_.size()) {
            selected_script_ = static_cast<size_t>(index);
            values_.clear();
            open_form();
        }
        return;
    }
    if (view_ != View::Form) {
        return;
    }
    const int32_t arg_count = static_cast<int32_t>(manifest_.args.size());
    if (index >= 0 && index < arg_count) {
        const auto& arg = manifest_.args[static_cast<size_t>(index)];
        prompt_arg_ = index;
        const auto it = values_.find(arg.name);
        open_prompt(PromptKind::ArgValue,
                    arg.label.empty() ? arg.name : arg.label,
                    it != values_.end() ? it->second : arg.default_value);
        return;
    }
    if (index == arg_count) {
        run_payload();
    }
    else if (index == arg_count + 1) {
        open_editor(scripts_[selected_script_], true);
    }
    else if (index == arg_count + 2) {
        open_editor(platform::payload_manifest_path(scripts_[selected_script_]), false);
    }
    else {
        show_list();
    }
}

void PayloadScreen::run_payload() {
    std::vector<std::string> argv;
    std::string error;
    if (!model::build_payload_argv(scripts_[selected_script_], manifest_, values_, &argv, &error)) {
        if (toast_) {
            toast_->show(error, view::widgets::ToastTone::Warning, 2800);
        }
        return;
    }
    output_.clear();
    view_ = View::Output;
    if (list_) {
        lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    }
    if (editor_ta_) {
        lv_obj_add_flag(editor_ta_, LV_OBJ_FLAG_HIDDEN);
    }
    if (text_label_) {
        lv_label_set_text(text_label_, "");
    }
    if (text_box_) {
        lv_obj_remove_flag(text_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (status_label_) {
        lv_label_set_text(status_label_, "Running payload...");
    }
    if (!runner_.start(argv, &PayloadScreen::on_output_trampoline, this, {}, manifest_.needs_root)) {
        if (toast_) {
            toast_->show("Could not start payload", view::widgets::ToastTone::Error, 2800);
        }
        open_form();
    }
}

void PayloadScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<PayloadScreen*>(owner)->on_output(text, exited);
}

void PayloadScreen::on_output(const std::string& text, bool exited) {
    if (output_.size() < 64 * 1024) {
        output_ += text;
    }
    if (text_label_) {
        lv_label_set_text(text_label_, output_.c_str());
    }
    if (exited) {
        output_ += "\n[process exited]";
        if (text_label_) {
            lv_label_set_text(text_label_, output_.c_str());
        }
        if (status_label_) {
            lv_label_set_text(status_label_, "Payload finished (ESC back)");
        }
    }
}

void PayloadScreen::prompt_ready_cb(lv_event_t* event) {
    auto* self = static_cast<PayloadScreen*>(lv_event_get_user_data(event));
    if (self) {
        self->submit_prompt();
    }
}

void PayloadScreen::editor_changed_cb(lv_event_t* event) {
    auto* self = static_cast<PayloadScreen*>(lv_event_get_user_data(event));
    if (self && self->view_ == View::Editor) {
        self->save_editor_text();
    }
}

std::unique_ptr<ModuleScreen> create_payload_screen(ModuleContext& context) {
    return std::make_unique<PayloadScreen>(context);
}

} // namespace screen
