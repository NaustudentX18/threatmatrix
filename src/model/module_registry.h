/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "capabilities.h"

#include <memory>
#include <string>
#include <vector>

namespace screen {
class BaseScreen;
class ModuleScreen;
struct ModuleContext;
struct ShellContext;
} // namespace screen

namespace model {

// One job, one screen, one honest capability state.
struct ModuleDescriptor {
    std::string id;
    std::string title;
    std::string summary;
    // The capability that must be detected before the module may run.
    platform::Capability gate{platform::Capability::Filesystem};
    // True for anything that transmits: also needs the per-session
    // authorized-use confirmation from docs/ETHICS.md.
    bool active{false};

    using Factory = std::unique_ptr<screen::ModuleScreen> (*)(screen::ModuleContext&);
    Factory factory{nullptr};
};

struct CategoryDescriptor {
    std::string id;
    std::string title;
    std::vector<ModuleDescriptor> modules;
};

// A shell-level destination that is not a module (Settings, About, ...).
struct ShellEntry {
    std::string id;
    std::string title;
    std::string summary;

    using Factory = std::unique_ptr<screen::BaseScreen> (*)(screen::ShellContext&);
    Factory factory{nullptr};
};

// Only implemented modules appear here. A roadmap item without code is not
// listed, because "coming soon" is not an honest module state.
const std::vector<CategoryDescriptor>& module_catalog();
const std::vector<ShellEntry>& shell_entries();

} // namespace model
