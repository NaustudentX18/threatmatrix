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
    // Run the command through `sudo -n --` (scoped, argv-only; no shell).
    bool needs_root{false};
    // For command-backed modules: the exact argv platform::ProcessRunner
    // execs (argv[0] resolved on $PATH). Empty for modules whose work is
    // implemented in C++ (e.g. the visualisation engine).
    std::vector<std::string> argv;

    using Factory = std::unique_ptr<screen::ModuleScreen> (*)(screen::ModuleContext&);
    Factory factory{nullptr};

    // Phosphor glyph codepoint (e.g. U+E4EA) rendered by the bundled
    // Phosphor-Fill.ttf icon font; empty renders no icon. Pure data so the
    // catalog fragments stay declarative.
    const char* glyph{""};
};

struct CategoryDescriptor {
    std::string id;
    std::string title;
    std::vector<ModuleDescriptor> modules;
    const char* glyph{""};
};

// A shell-level destination that is not a module (Settings, About, ...).
struct ShellEntry {
    std::string id;
    std::string title;
    std::string summary;

    using Factory = std::unique_ptr<screen::BaseScreen> (*)(screen::ShellContext&);
    Factory factory{nullptr};
    const char* glyph{""};
};

// Only implemented modules appear here. A roadmap item without code is not
// listed, because "coming soon" is not an honest module state.
const std::vector<CategoryDescriptor>& module_catalog();
const std::vector<ShellEntry>& shell_entries();

// Pure filter predicate for the type-to-filter menu: true when the module's
// title contains `filter` as a case-insensitive substring. An empty filter
// matches everything. Pure and unit-tested; no LVGL.
bool module_matches_filter(const ModuleDescriptor& module, const std::string& filter);

} // namespace model
