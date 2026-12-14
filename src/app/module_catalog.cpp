/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "module_registry.h"

#include "about_screen.h"
#include "settings_screen.h"

#include <memory>

namespace model {
namespace {

std::unique_ptr<screen::BaseScreen> create_settings_screen(screen::ShellContext& context) {
    return std::make_unique<screen::SettingsScreen>(context);
}

std::unique_ptr<screen::BaseScreen> create_about_screen(screen::ShellContext& context) {
    return std::make_unique<screen::AboutScreen>(context);
}

} // namespace

// The single place where implemented modules and shell destinations are
// registered. A roadmap item without code is deliberately absent: an empty
// or "coming soon" row is not an honest module state.
const std::vector<CategoryDescriptor>& module_catalog() {
    static const std::vector<CategoryDescriptor> catalog = {};
    return catalog;
}

const std::vector<ShellEntry>& shell_entries() {
    static const std::vector<ShellEntry> entries = {
        {"settings", "Settings", "Brightness, screen timeout, colour mode, rotation.", &create_settings_screen},
        {"about", "About", "Version, attribution, armed modules, regulatory notice.", &create_about_screen},
    };
    return entries;
}

} // namespace model
