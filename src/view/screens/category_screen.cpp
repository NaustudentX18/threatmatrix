/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "category_screen.h"

#include "asset_manager.h"
#include "capabilities.h"
#include "module_registry.h"

namespace screen {
namespace {

const char* gate_tag(const model::ModuleDescriptor& module) {
    if (module.active) {
        return "active";
    }
    return platform::capability_monitor().available(module.gate) ? "ready" : "unavailable";
}

} // namespace

CategoryScreen::CategoryScreen(ShellContext& context, std::size_t category_index)
    : BaseScreen(context.view_model, context.assets), context_(context), category_index_(category_index) {
    init();
}

void CategoryScreen::build_content(lv_obj_t* content) {
    const auto& categories = model::module_catalog();
    if (category_index_ >= categories.size()) {
        set_title("Category");
        return;
    }
    const auto& category = categories[category_index_];

    set_title(category.title);
    set_nav_hints({
        {"F/X", "Move"},
        {"ENTER", "Open"},
        {"ESC", "Back"},
    });

    // Hotplug: re-probe the gates when the list is opened.
    platform::capability_monitor().invalidate();

    list_ = std::make_unique<view::widgets::FocusList>(content, view_model(), assets(), group());
    list_->build();
    for (const auto& module : category.modules) {
        list_->add_row(module.title, gate_tag(module));
    }

    list_->set_on_activate([this](int32_t index) {
        context_.navigator.push_module(category_index_, static_cast<std::size_t>(index));
    });
    list_->focus_selected();
}

void CategoryScreen::on_resume() {
    if (list_) {
        list_->focus_selected();
    }
}

} // namespace screen
