/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "../../view/ui_const.h"
#include "../module_catalog.h"

#include "matrix_screen.h"

namespace model {
namespace catalog {

const std::vector<ModuleDescriptor>& signal() {
    static const std::vector<ModuleDescriptor> rows = {
        {"matrix", "Signal Matrix", "Live Wi-Fi RSSI with spectrum and waterfall.",
         platform::Capability::Filesystem, false, false, {}, &screen::create_matrix_screen, view::ICON_WAVE},
    };
    return rows;
}

} // namespace catalog
} // namespace model
