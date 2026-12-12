/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_registry.h"

#include <cstddef>

namespace app {
class AssetManager;
class SettingsStore;
}

namespace viewmodel {
class BaseViewModel;
}

namespace screen {

// Screens never touch the screen stack directly; they ask the navigator.
class Navigator {
public:
    virtual ~Navigator() = default;

    virtual void push_category(std::size_t category_index) = 0;
    virtual void push_module(std::size_t category_index, std::size_t module_index) = 0;
    virtual void push_shell_entry(std::size_t entry_index) = 0;
    // Returns false when already at the root screen.
    virtual bool pop() = 0;
};

// What a shell-level screen (Settings, About, ...) is handed at construction.
struct ShellContext {
    viewmodel::BaseViewModel& view_model;
    app::AssetManager& assets;
    Navigator& navigator;
    app::SettingsStore& settings;
};

// What a module screen is handed at construction.
struct ModuleContext {
    viewmodel::BaseViewModel& view_model;
    app::AssetManager& assets;
    Navigator& navigator;
    app::SettingsStore& settings;
    const model::ModuleDescriptor& descriptor;
};

} // namespace screen
