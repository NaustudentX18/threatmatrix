/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "root_screen.h"

#include "asset_manager.h"
#include "i18n.h"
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
    actions_.clear();

    const auto& categories = model::module_catalog();
    bool tools_header = false;
    for (std::size_t i = 0; i < categories.size(); ++i) {
        const auto& category = categories[i];
        if (i == 0) {
            list_->add_header(app::i18n::tr("RADIOS & RECON"));
        }
        else if (!tools_header && category.id == "hardware") {
            list_->add_header(app::i18n::tr("TOOLS & HARDWARE"));
            tools_header = true;
        }
        const std::string count = std::to_string(category.modules.size()) + " " +
                                  app::i18n::tr(category.modules.size() == 1 ? "tool" : "tools");
        list_->add_row(app::i18n::tr(category.title), count, true, category.glyph);
        actions_.push_back(Action{false, i});
    }

    list_->add_header(app::i18n::tr("SYSTEM"));
    const auto& entries = model::shell_entries();
    for (std::size_t i = 0; i < entries.size(); ++i) {
        list_->add_row(app::i18n::tr(entries[i].title), "", true, entries[i].glyph);
        actions_.push_back(Action{true, i});
    }

    list_->set_on_activate([this](int32_t index) {
        if (index < 0 || static_cast<std::size_t>(index) >= actions_.size()) {
            return;
        }
        const Action& action = actions_[static_cast<std::size_t>(index)];
        if (action.shell) {
            context_.navigator.push_shell_entry(action.index);
        }
        else {
            context_.navigator.push_category(action.index);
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
