/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_registry.h"

#include <vector>

// Per-category catalog fragments. One file per category; module_catalog()
// concatenates them in order. Adding a tool is one row in its category file.
namespace model {
namespace catalog {

const std::vector<ModuleDescriptor>& wifi();
const std::vector<ModuleDescriptor>& bluetooth();
const std::vector<ModuleDescriptor>& network();
const std::vector<ModuleDescriptor>& signal();
const std::vector<ModuleDescriptor>& hardware();
const std::vector<ModuleDescriptor>& system();
const std::vector<ModuleDescriptor>& controls();
const std::vector<ModuleDescriptor>& workflow();

} // namespace catalog
} // namespace model
