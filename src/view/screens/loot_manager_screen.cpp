/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "loot_manager_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "theme.h"
#include "toast.h"
#include "ui_const.h"

#include <cstdio>
#include <filesystem>
#include <fstream>

namespace screen {

LootManagerScreen::LootManagerScreen(ModuleContext& context) : ModuleScreen(context) {
}

LootManagerScreen::~LootManagerScreen() = default;

void LootManagerScreen::start_module() {
    set_state(State::Running, "");
}

bool LootManagerScreen::handle_back() {
    if (prompt_box_ && !lv_obj_has_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN)) {
        close_prompt();
        view_ = View::Actions;
        show_actions();
        return true;
    }
    if (view_ == View::Preview || view_ == View::Actions || view_ == View::ConfirmDelete) {
        if (text_box_) {
            lv_obj_add_flag(text_box_, LV_OBJ_FLAG_HIDDEN);
        }
        if (list_) {
            lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
        }
        if (view_ == View::Actions) {
            show_list();
        }
        else {
            view_ = View::Actions;
            show_actions();
        }
        return true;
    }
    return false;
}

void LootManagerScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_label_set_text(status_label_, "Loot manager");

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
    lv_label_set_text(prompt_label_, "New file name:");
    prompt_input_ = lv_textarea_create(prompt_box_);
    lv_obj_set_width(prompt_input_, 292);
    lv_obj_set_height(prompt_input_, 28);
    lv_obj_set_pos(prompt_input_, 4, 18);
    lv_textarea_set_one_line(prompt_input_, true);
    lv_textarea_set_max_length(prompt_input_, 120);
    lv_obj_set_style_text_font(prompt_input_, face, 0);
    lv_obj_add_event_cb(prompt_input_, prompt_ready_cb, LV_EVENT_READY, this);
    lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);

    toast_ = std::make_unique<view::widgets::Toast>(root(), view_model(), assets());
    toast_->build();
    show_list();
}

void LootManagerScreen::show_list() {
    view_ = View::List;
    files_ = platform::list_loot_files();
    if (!list_) {
        return;
    }
    lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    if (text_box_) {
        lv_obj_add_flag(text_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (prompt_box_) {
        lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
    }
    list_->clear();
    for (const auto& file : files_) {
        char size[32]{};
        std::snprintf(size, sizeof(size), "%llu B", static_cast<unsigned long long>(file.bytes));
        list_->add_row(file.relative, size, true, view::ICON_FILE_TEXT);
    }
    if (files_.empty()) {
        list_->add_row("(no loot files)", "");
    }
    if (status_label_) {
        lv_label_set_text(status_label_, (std::to_string(files_.size()) + " loot files").c_str());
    }
    list_->focus_selected();
}

void LootManagerScreen::show_actions() {
    view_ = View::Actions;
    if (!list_) {
        return;
    }
    lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    if (text_box_) {
        lv_obj_add_flag(text_box_, LV_OBJ_FLAG_HIDDEN);
    }
    list_->clear();
    if (selected_ >= files_.size()) {
        show_list();
        return;
    }
    list_->add_row("Preview", files_[selected_].relative, true, view::ICON_EYE);
    list_->add_row("Rename", "change filename", true, view::ICON_FILE_TEXT);
    list_->add_row("Delete", "confirm next", true, view::ICON_TRASH);
    list_->add_row("< Back", "", true, view::ICON_SQUARE_ARROW_LEFT);
    if (status_label_) {
        lv_label_set_text(status_label_, files_[selected_].relative.c_str());
    }
    list_->focus_selected();
}

void LootManagerScreen::activate(int32_t index) {
    if (view_ == View::Actions) {
        if (index == 0) {
            preview_file(files_[selected_].path);
        }
        else if (index == 1) {
            open_rename();
        }
        else if (index == 2) {
            view_ = View::ConfirmDelete;
            list_->clear();
            list_->add_row("Confirm delete", files_[selected_].relative, true, view::ICON_TRASH);
            list_->add_row("Cancel", "", true, view::ICON_SQUARE_ARROW_LEFT);
            if (status_label_) {
                lv_label_set_text(status_label_, ("Delete " + files_[selected_].relative + "?").c_str());
            }
            list_->focus_selected();
        }
        else if (index == 3) {
            show_list();
        }
        return;
    }
    if (view_ == View::ConfirmDelete) {
        if (index == 0) {
            std::string error;
            if (!platform::delete_loot_file(files_[selected_].path, &error)) {
                if (toast_) {
                    toast_->show("Delete failed: " + error, view::widgets::ToastTone::Error, 2800);
                }
            }
            else if (toast_) {
                toast_->show("Deleted", view::widgets::ToastTone::Success, 2000);
            }
            show_list();
        }
        else {
            show_actions();
        }
        return;
    }
    if (view_ == View::Preview || view_ == View::Rename) {
        return;
    }
    if (index >= 0 && static_cast<size_t>(index) < files_.size()) {
        selected_ = static_cast<size_t>(index);
        show_actions();
    }
}

void LootManagerScreen::preview_file(const std::string& path) {
    view_ = View::Preview;
    std::ifstream file(path, std::ios::binary);
    std::string content(6000, '\0');
    if (file) {
        file.read(content.data(), static_cast<std::streamsize>(content.size()));
        content.resize(static_cast<size_t>(file.gcount()));
    }
    if (text_label_) {
        lv_label_set_text(text_label_, content.c_str());
    }
    if (list_) {
        lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    }
    if (text_box_) {
        lv_obj_remove_flag(text_box_, LV_OBJ_FLAG_HIDDEN);
    }
}

void LootManagerScreen::open_rename() {
    view_ = View::Rename;
    if (!prompt_box_ || !prompt_input_) {
        return;
    }
    const std::string relative = files_[selected_].relative;
    std::string base = std::filesystem::path(relative).filename().string();
    lv_label_set_text(prompt_label_, ("Rename " + base).c_str());
    lv_textarea_set_text(prompt_input_, base.c_str());
    lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
    lv_group_focus_obj(prompt_input_);
}

void LootManagerScreen::submit_rename() {
    if (view_ != View::Rename || !prompt_input_ || selected_ >= files_.size()) {
        return;
    }
    const std::string new_name = lv_textarea_get_text(prompt_input_);
    std::string error;
    if (!platform::rename_loot_file(files_[selected_].path, new_name, &error)) {
        if (toast_) {
            toast_->show("Rename failed: " + error, view::widgets::ToastTone::Error, 2800);
        }
        return;
    }
    if (toast_) {
        toast_->show("Renamed", view::widgets::ToastTone::Success, 2000);
    }
    close_prompt();
    show_list();
}

void LootManagerScreen::close_prompt() {
    if (prompt_box_) {
        lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (list_) {
        lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    }
}

void LootManagerScreen::prompt_ready_cb(lv_event_t* event) {
    auto* self = static_cast<LootManagerScreen*>(lv_event_get_user_data(event));
    if (self) {
        self->submit_rename();
    }
}

std::unique_ptr<ModuleScreen> create_loot_manager_screen(ModuleContext& context) {
    return std::make_unique<LootManagerScreen>(context);
}

} // namespace screen
