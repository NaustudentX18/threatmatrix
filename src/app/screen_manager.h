/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "asset_manager.h"
#include "base_viewmodel.h"
#include "settings_store.h"
#include "shell_context.h"

#include "lvgl.h"

#include <functional>
#include <memory>
#include <vector>

namespace app {

// Owns the screen stack. Short Esc pops one level; at the root it reports
// false so the shell can show the exit hint.
class ScreenManager : public screen::Navigator {
public:
    ScreenManager(viewmodel::BaseViewModel& view_model, AssetManager& assets, SettingsStore& settings);
    ~ScreenManager() override;

    ScreenManager(const ScreenManager&) = delete;
    ScreenManager& operator=(const ScreenManager&) = delete;

    void start();
    // Rebuilds the screen stack from the root (used after a language change).
    void restart();

    void push_category(std::size_t category_index) override;
    void push_module(std::size_t category_index, std::size_t module_index) override;
    void push_shell_entry(std::size_t entry_index) override;
    bool pop() override;

    void push_first_run(std::function<void()> on_acknowledge);
    void push_pin_lock();

    screen::BaseScreen* current();
    lv_obj_t* current_screen() const;

private:
    // A screen keeps a reference to the context it was built with, so the
    // stack entry owns that context for as long as the screen lives. Building
    // the context on the caller's stack leaves every screen with a dangling
    // reference the first time it uses context_ after the push has returned.
    struct ScreenEntry {
        std::unique_ptr<screen::BaseScreen> screen;
        std::unique_ptr<screen::ShellContext> shell_context;
        std::unique_ptr<screen::ModuleContext> module_context;
    };

    void push(std::unique_ptr<screen::BaseScreen> next,
              std::unique_ptr<screen::ShellContext> shell_context,
              std::unique_ptr<screen::ModuleContext> module_context = nullptr);

    viewmodel::BaseViewModel& view_model_;
    AssetManager& assets_;
    SettingsStore& settings_;
    std::vector<ScreenEntry> stack_;
};

} // namespace app
