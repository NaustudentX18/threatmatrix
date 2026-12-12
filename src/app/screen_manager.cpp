/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "screen_manager.h"

#include "category_screen.h"
#include "first_run_screen.h"
#include "module_registry.h"
#include "module_screen.h"
#include "root_screen.h"

#include <utility>

namespace app {

ScreenManager::ScreenManager(viewmodel::BaseViewModel& view_model,
                             AssetManager& assets,
                             SettingsStore& settings)
    : view_model_(view_model), assets_(assets), settings_(settings) {
}

ScreenManager::~ScreenManager() {
    // LVGL warns when the active screen is deleted; park on a scratch screen.
    lv_obj_t* scratch = lv_obj_create(nullptr);
    lv_screen_load(scratch);

    while (!stack_.empty()) {
        auto screen = std::move(stack_.back());
        stack_.pop_back();
        if (screen) {
            screen->on_close();
        }
    }

    lv_obj_delete(scratch);
}

void ScreenManager::start() {
    if (!stack_.empty()) {
        return;
    }

    screen::ShellContext context{view_model_, assets_, *this, settings_};
    push(std::make_unique<screen::RootScreen>(context));
}

void ScreenManager::push_category(std::size_t category_index) {
    screen::ShellContext context{view_model_, assets_, *this, settings_};
    push(std::make_unique<screen::CategoryScreen>(context, category_index));
}

void ScreenManager::push_module(std::size_t category_index, std::size_t module_index) {
    const auto& categories = model::module_catalog();
    if (category_index >= categories.size()) {
        return;
    }
    const auto& modules = categories[category_index].modules;
    if (module_index >= modules.size()) {
        return;
    }
    const auto& descriptor = modules[module_index];
    if (!descriptor.factory) {
        return;
    }

    screen::ModuleContext context{view_model_, assets_, *this, settings_, descriptor};
    push(descriptor.factory(context));
}

void ScreenManager::push_shell_entry(std::size_t entry_index) {
    const auto& entries = model::shell_entries();
    if (entry_index >= entries.size() || !entries[entry_index].factory) {
        return;
    }

    screen::ShellContext context{view_model_, assets_, *this, settings_};
    push(entries[entry_index].factory(context));
}

void ScreenManager::push_first_run(std::function<void()> on_acknowledge) {
    screen::ShellContext context{view_model_, assets_, *this, settings_};
    push(std::make_unique<screen::FirstRunScreen>(context, std::move(on_acknowledge)));
}

bool ScreenManager::pop() {
    if (stack_.size() <= 1) {
        return false;
    }

    auto closing = std::move(stack_.back());
    stack_.pop_back();
    if (closing) {
        closing->on_close();
    }
    closing.reset();

    if (auto* top = current()) {
        lv_screen_load(top->root());
        top->on_resume();
    }
    return true;
}

screen::BaseScreen* ScreenManager::current() {
    return stack_.empty() ? nullptr : stack_.back().get();
}

lv_obj_t* ScreenManager::current_screen() const {
    return stack_.empty() ? nullptr : stack_.back()->root();
}

void ScreenManager::push(std::unique_ptr<screen::BaseScreen> next) {
    if (!next || !next->root()) {
        return;
    }
    stack_.push_back(std::move(next));
    if (auto* top = current()) {
        lv_screen_load(top->root());
        top->on_open();
    }
}

} // namespace app
