/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "root_screen.h"

#include "asset_manager.h"
#include "module_registry.h"

#include <string>

namespace screen {

RootScreen::RootScreen(ShellContext& context)
    : BaseScreen(context.view_model, context.assets), context_(context) {
    init();
}

void RootScreen::build_content(lv_obj_t* content) {
    set_title("Threat Matrix");
    set_nav_hints({
        {"F/X", "Move"},
        {"ENTER", "Open"},
        {"HOLD ESC", "Exit"},
    });

    list_ = std::make_unique<view::widgets::FocusList>(content, view_model(), assets(), group());
    list_->build();

    const auto& categories = model::module_catalog();
    category_count_ = categories.size();
    for (const auto& category : categories) {
        const std::string count =
            std::to_string(category.modules.size()) + (category.modules.size() == 1 ? " module" : " modules");
        list_->add_row(category.title, count);
    }

    const auto& entries = model::shell_entries();
    for (const auto& entry : entries) {
        list_->add_row(entry.title);
    }

    list_->set_on_activate([this](int32_t index) {
        const auto row = static_cast<std::size_t>(index);
        if (row < category_count_) {
            context_.navigator.push_category(row);
        }
        else {
            context_.navigator.push_shell_entry(row - category_count_);
        }
    });
    list_->focus_selected();
}

void RootScreen::on_resume() {
    if (list_) {
        list_->focus_selected();
    }
}

} // namespace screen
