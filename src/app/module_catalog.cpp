/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "module_registry.h"

namespace model {

// The single place where implemented modules and shell destinations are
// registered. A roadmap item without code is deliberately absent: an empty
// or "coming soon" row is not an honest module state.
const std::vector<CategoryDescriptor>& module_catalog() {
    static const std::vector<CategoryDescriptor> catalog = [] {
        std::vector<CategoryDescriptor> categories;
        return categories;
    }();
    return catalog;
}

const std::vector<ShellEntry>& shell_entries() {
    static const std::vector<ShellEntry> entries = [] {
        std::vector<ShellEntry> shell_entries;
        return shell_entries;
    }();
    return entries;
}

} // namespace model
