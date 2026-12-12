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
    ScreenManager(viewmodel::BaseViewModel& view_model,
                  AssetManager& assets,
                  SettingsStore& settings);
    ~ScreenManager() override;

    ScreenManager(const ScreenManager&) = delete;
    ScreenManager& operator=(const ScreenManager&) = delete;

    void start();

    void push_category(std::size_t category_index) override;
    void push_module(std::size_t category_index, std::size_t module_index) override;
    void push_shell_entry(std::size_t entry_index) override;
    bool pop() override;

    void push_first_run(std::function<void()> on_acknowledge);

    screen::BaseScreen* current();
    lv_obj_t* current_screen() const;

private:
    void push(std::unique_ptr<screen::BaseScreen> next);

    viewmodel::BaseViewModel& view_model_;
    AssetManager& assets_;
    SettingsStore& settings_;
    std::vector<std::unique_ptr<screen::BaseScreen>> stack_;
};

} // namespace app
