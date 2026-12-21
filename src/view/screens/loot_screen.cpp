/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "loot_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "focus_list.h"
#include "loot.h"
#include "settings_store.h"
#include "theme.h"
#include "toast.h"
#include "ui_const.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace screen {
namespace {

constexpr std::size_t kPreviewBytes = 7000;

std::string format_size(std::uintmax_t bytes) {
    char buffer[32]{};
    if (bytes >= 1024 * 1024) {
        std::snprintf(buffer, sizeof(buffer), "%.1f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
    }
    else if (bytes >= 1024) {
        std::snprintf(buffer, sizeof(buffer), "%.1f KB", static_cast<double>(bytes) / 1024.0);
    }
    else {
        std::snprintf(buffer, sizeof(buffer), "%llu B", static_cast<unsigned long long>(bytes));
    }
    return buffer;
}

} // namespace

LootScreen::LootScreen(ShellContext& context) : BaseScreen(context.view_model, context.assets), context_(context) {
    init();
}

LootScreen::~LootScreen() = default;

void LootScreen::export_loot_now() {
    export_all();
}

void LootScreen::export_all() {
    const std::string dest = context_.settings.settings().export_dest;
    if (dest.empty()) {
        if (toast_) {
            toast_->show("No export destination set (Settings > Loot export).",
                         view::widgets::ToastTone::Warning,
                         3600);
        }
        return;
    }
    const std::string target = platform::export_loot(dest);
    if (target.empty()) {
        if (toast_) {
            toast_->show("Export failed: destination not writable (" + dest + ")",
                         view::widgets::ToastTone::Error,
                         4200);
        }
        return;
    }
    if (toast_) {
        toast_->show_highlighted("Exported loot to ", target, "", view::widgets::ToastTone::Success, 4200, true);
    }
    if (status_label_) {
        lv_label_set_text(status_label_, ("Exported to " + target).c_str());
    }
}

void LootScreen::build_content(lv_obj_t* content) {
    set_title("Loot");
    set_nav_hints({
        {"F/X", "Move"},
        {"ENTER", "Preview"},
        {"F12", "Export"},
        {"ESC", "Back"},
    });

    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(content);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_obj_set_height(status_label_, 14);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    list_ = std::make_unique<view::widgets::FocusList>(content, view_model(), assets(), group());
    list_->build();
    lv_obj_set_height(list_->root(), 92);
    lv_obj_align(list_->root(), LV_ALIGN_TOP_MID, 0, 16);
    list_->set_on_activate([this](int32_t index) { preview(index); });

    preview_box_ = lv_obj_create(content);
    lv_obj_remove_style_all(preview_box_);
    lv_obj_set_pos(preview_box_, 2, 16);
    lv_obj_set_size(preview_box_, 316, 92);
    lv_obj_set_style_pad_all(preview_box_, 2, 0);
    lv_obj_set_scroll_dir(preview_box_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(preview_box_, LV_SCROLLBAR_MODE_AUTO);

    preview_label_ = lv_label_create(preview_box_);
    lv_label_set_long_mode(preview_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(preview_label_, LV_PCT(100));
    lv_obj_set_style_text_font(preview_label_, face, 0);
    reactive::bind_theme(preview_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_obj_add_flag(preview_box_, LV_OBJ_FLAG_HIDDEN);

    toast_ = std::make_unique<view::widgets::Toast>(root(), view_model(), assets());
    toast_->build();

    rebuild();
}

void LootScreen::on_resume() {
    if (list_) {
        lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
        list_->focus_selected();
    }
    if (preview_box_) {
        lv_obj_add_flag(preview_box_, LV_OBJ_FLAG_HIDDEN);
    }
}

bool LootScreen::handle_back() {
    if (preview_box_ && !lv_obj_has_flag(preview_box_, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_add_flag(preview_box_, LV_OBJ_FLAG_HIDDEN);
        if (list_) {
            lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
            list_->focus_selected();
        }
        return true;
    }
    return false;
}

void LootScreen::rebuild() {
    entries_.clear();
    std::error_code error;
    const std::filesystem::path root(platform::loot_root());
    if (std::filesystem::is_directory(root, error)) {
        for (const auto& entry : std::filesystem::recursive_directory_iterator(root, error)) {
            if (error) {
                break;
            }
            std::error_code inner;
            if (!entry.is_regular_file(inner)) {
                continue;
            }
            Entry item;
            item.path = entry.path().string();
            item.display = std::filesystem::relative(entry.path(), root, inner).string();
            item.size = entry.file_size(inner);
            entries_.push_back(std::move(item));
        }
    }
    std::sort(entries_.begin(), entries_.end(), [](const Entry& a, const Entry& b) {
        return a.display > b.display;
    });
    if (!list_) {
        return;
    }
    list_->clear();
    for (const auto& item : entries_) {
        list_->add_row(item.display, format_size(item.size), true, view::ICON_FILE_TEXT);
    }
    if (entries_.empty()) {
        list_->add_row("(no captures yet)", "");
    }
    if (status_label_) {
        const std::string status = std::to_string(entries_.size()) + " files in loot";
        lv_label_set_text(status_label_, status.c_str());
    }
    list_->focus_selected();
}

void LootScreen::preview(int32_t index) {
    if (index < 0 || static_cast<std::size_t>(index) >= entries_.size() || !preview_label_) {
        return;
    }
    const auto& entry = entries_[static_cast<std::size_t>(index)];
    std::ifstream file(entry.path, std::ios::binary);
    std::string content;
    if (file) {
        content.resize(kPreviewBytes);
        file.read(content.data(), static_cast<std::streamsize>(content.size()));
        content.resize(static_cast<std::size_t>(file.gcount()));
    }
    bool binary = false;
    for (unsigned char ch : content) {
        if (ch == 0 || (ch < 0x09) || (ch > 0x0d && ch < 0x20)) {
            binary = true;
            break;
        }
    }
    std::string text;
    if (binary) {
        text = entry.display + "\n[" + format_size(entry.size) + " binary capture]\n" + entry.path;
    }
    else {
        text = entry.display + " (" + format_size(entry.size) + ")\n" + content;
    }
    lv_label_set_text(preview_label_, text.c_str());
    lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(preview_box_, LV_OBJ_FLAG_HIDDEN);
}

std::unique_ptr<BaseScreen> create_loot_screen(ShellContext& context) {
    return std::make_unique<LootScreen>(context);
}

} // namespace screen
