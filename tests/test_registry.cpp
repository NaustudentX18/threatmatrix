/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "module_registry.h"
#include "test_support.h"

#include <set>
#include <string>

TEST(catalog_ids_are_unique_and_complete) {
    std::set<std::string> ids;
    for (const auto& category : model::module_catalog()) {
        CHECK(!category.id.empty());
        CHECK(!category.title.empty());
        CHECK(ids.insert(category.id).second);

        for (const auto& module : category.modules) {
            CHECK(!module.id.empty());
            CHECK(!module.title.empty());
            CHECK(!module.summary.empty());
            CHECK(module.factory != nullptr);
            CHECK(ids.insert(module.id).second);
        }
    }
}

TEST(shell_entries_are_unique_and_complete) {
    std::set<std::string> ids;
    for (const auto& entry : model::shell_entries()) {
        CHECK(!entry.id.empty());
        CHECK(!entry.title.empty());
        CHECK(entry.factory != nullptr);
        CHECK(ids.insert(entry.id).second);
    }
}

TEST(active_modules_are_declared_with_a_gate) {
    for (const auto& category : model::module_catalog()) {
        for (const auto& module : category.modules) {
            if (module.active) {
                // Anything that transmits must be gated on detected hardware.
                CHECK(module.gate != platform::Capability::Filesystem);
            }
        }
    }
}
