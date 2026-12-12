/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "base_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "theme.h"

namespace screen {
namespace {

lv_group_t* ensure_default_group() {
    lv_group_t* group = lv_group_get_default();
    if (!group) {
        group = lv_group_create();
        lv_group_set_default(group);
    }
    return group;
}

} // namespace

BaseScreen::BaseScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : view_model_(view_model), assets_(assets) {
}

BaseScreen::~BaseScreen() {
    for (auto* object : focusables_) {
        if (object && lv_obj_is_valid(object)) {
            lv_group_remove_obj(object);
        }
    }
    focusables_.clear();

    title_bar_.reset();
    nav_bar_.reset();

    if (root_ && lv_obj_is_valid(root_)) {
        lv_obj_delete(root_);
    }
}

void BaseScreen::init() {
    if (root_) {
        return;
    }

    root_ = lv_obj_create(nullptr);
    lv_obj_remove_style_all(root_);
    lv_obj_clear_flag(root_, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_size(root_, view::kScreenWidth, view::kScreenHeight);
    reactive::bind_theme(root_, view_model_.dark_mode_subject(), reactive::ThemeRole::Screen);

    title_bar_ = std::make_unique<view::widgets::TitleBar>(root_, view_model_, assets_);
    title_bar_->build();
    title_bar_->set_title("Threat Matrix");

    nav_bar_ = std::make_unique<view::widgets::NavBar>(root_, view_model_, assets_);
    nav_bar_->build();

    content_ = lv_obj_create(root_);
    lv_obj_remove_style_all(content_);
    lv_obj_set_size(content_, LV_PCT(100), view::kContentHeight);
    lv_obj_align(content_, LV_ALIGN_TOP_MID, 0, view::kTitleBarHeight);
    lv_obj_clear_flag(content_, LV_OBJ_FLAG_SCROLLABLE);
    reactive::bind_theme(content_, view_model_.dark_mode_subject(), reactive::ThemeRole::Surface);

    build_content(content_);
}

lv_obj_t* BaseScreen::root() const {
    return root_;
}

lv_obj_t* BaseScreen::content() const {
    return content_;
}

void BaseScreen::set_title(const std::string& title) {
    if (title_bar_) {
        title_bar_->set_title(title);
    }
}

void BaseScreen::set_nav_hints(std::vector<view::widgets::NavHint> hints) {
    if (nav_bar_) {
        nav_bar_->set_hints(std::move(hints));
    }
}

bool BaseScreen::handle_back() {
    return false;
}

view::widgets::HelpContent BaseScreen::help_content() const {
    view::widgets::HelpContent content;
    content.title = "Keyboard";
    content.rows = {
        {"F / X", "Up / Down"},
        {"Z / C", "Left / Right"},
        {"ENTER", "Select"},
        {"ESC", "Back one level"},
        {"HOLD ESC", "Exit app"},
    };
    return content;
}

void BaseScreen::add_focusable(lv_obj_t* object) {
    if (!object) {
        return;
    }
    lv_group_add_obj(ensure_default_group(), object);
    focusables_.push_back(object);
}

viewmodel::BaseViewModel& BaseScreen::view_model() {
    return view_model_;
}

app::AssetManager& BaseScreen::assets() {
    return assets_;
}

} // namespace screen
