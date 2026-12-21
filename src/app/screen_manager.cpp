/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "screen_manager.h"

#include "category_screen.h"
#include "first_run_screen.h"
#include "linux_input.h"
#include "module_registry.h"
#include "module_screen.h"
#include "pin_lock_screen.h"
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
        auto entry = std::move(stack_.back());
        stack_.pop_back();
        if (entry.screen) {
            entry.screen->on_close();
            entry.screen.reset();
        }
    }

    lv_obj_delete(scratch);
}

void ScreenManager::start() {
    if (!stack_.empty()) {
        return;
    }

    auto context = std::unique_ptr<screen::ShellContext>(
        new screen::ShellContext{view_model_, assets_, *this, settings_});
    auto screen = std::make_unique<screen::RootScreen>(*context);
    push(std::move(screen), std::move(context));
}

void ScreenManager::restart() {
    lv_obj_t* scratch = lv_obj_create(nullptr);
    lv_screen_load(scratch);
    while (!stack_.empty()) {
        auto entry = std::move(stack_.back());
        stack_.pop_back();
        if (entry.screen) {
            entry.screen->on_close();
            entry.screen.reset();
        }
    }
    lv_obj_delete(scratch);
    start();
}

void ScreenManager::push_category(std::size_t category_index) {
    auto context = std::unique_ptr<screen::ShellContext>(
        new screen::ShellContext{view_model_, assets_, *this, settings_});
    auto screen = std::make_unique<screen::CategoryScreen>(*context, category_index);
    push(std::move(screen), std::move(context));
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

    auto context = std::make_unique<screen::ModuleContext>(
        screen::ModuleContext{view_model_, assets_, *this, settings_, descriptor});
    auto screen = descriptor.factory(*context);
    push(std::move(screen), nullptr, std::move(context));
}

void ScreenManager::push_shell_entry(std::size_t entry_index) {
    const auto& entries = model::shell_entries();
    if (entry_index >= entries.size() || !entries[entry_index].factory) {
        return;
    }

    auto context = std::unique_ptr<screen::ShellContext>(
        new screen::ShellContext{view_model_, assets_, *this, settings_});
    auto screen = entries[entry_index].factory(*context);
    push(std::move(screen), std::move(context));
}

void ScreenManager::push_pin_lock() {
    auto context = std::unique_ptr<screen::ShellContext>(
        new screen::ShellContext{view_model_, assets_, *this, settings_});
    auto screen = std::make_unique<screen::PinLockScreen>(*context);
    push(std::move(screen), std::move(context));
}

void ScreenManager::push_first_run(std::function<void()> on_acknowledge) {
    auto context = std::unique_ptr<screen::ShellContext>(
        new screen::ShellContext{view_model_, assets_, *this, settings_});
    auto screen = std::make_unique<screen::FirstRunScreen>(*context, std::move(on_acknowledge));
    push(std::move(screen), std::move(context));
}

bool ScreenManager::pop() {
    if (stack_.size() <= 1) {
        return false;
    }

    auto closing = std::move(stack_.back());
    stack_.pop_back();
    if (closing.screen) {
        closing.screen->on_close();
    }

    // Load the screen underneath and give it focus back before the popped one
    // is destroyed. Deleting the active screen first leaves the display
    // without one and LVGL warns; removing the popped screen's rows from the
    // shared group while one of them still holds focus makes LVGL refocus a
    // row of the screen underneath, which overwrites its remembered selection.
    // Destroying it from inside its own event handler is safe: LVGL stops
    // sending the event as soon as the target is gone.
    if (auto* top = current()) {
        lv_screen_load(top->root());
        platform::set_active_group(top->group());
        top->on_resume();
    }
    closing.screen.reset();
    closing.shell_context.reset();
    closing.module_context.reset();
    return true;
}

screen::BaseScreen* ScreenManager::current() {
    return stack_.empty() ? nullptr : stack_.back().screen.get();
}

lv_obj_t* ScreenManager::current_screen() const {
    return stack_.empty() ? nullptr : stack_.back().screen->root();
}

void ScreenManager::push(std::unique_ptr<screen::BaseScreen> next,
                         std::unique_ptr<screen::ShellContext> shell_context,
                         std::unique_ptr<screen::ModuleContext> module_context) {
    if (!next || !next->root()) {
        return;
    }
    stack_.push_back(ScreenEntry{std::move(next), std::move(shell_context), std::move(module_context)});
    if (auto* top = current()) {
        lv_screen_load(top->root());
        platform::set_active_group(top->group());
        top->on_open();
    }
}

} // namespace app
