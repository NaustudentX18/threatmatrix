/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "../../view/ui_const.h"
#include "../module_catalog.h"

#include "automation_screen.h"
#include "engagement_screen.h"
#include "loot_manager_screen.h"
#include "payload_screen.h"
#include "webui_screen.h"

namespace model {
namespace catalog {

const std::vector<ModuleDescriptor>& workflow() {
    static const std::vector<ModuleDescriptor> rows = {
        {"engagement",
         "Engagement",
         "Engagement metadata, reports (MD/HTML/JSON) and loot ZIP with SHA-256 manifest.",
         platform::Capability::Filesystem,
         false,
         false,
         {},
         &screen::create_engagement_screen,
         view::ICON_FILE_TEXT},
        {"loot-manager",
         "Loot manager",
         "Browse, preview, rename and delete loot files (timeline-logged).",
         platform::Capability::Filesystem,
         false,
         false,
         {},
         &screen::create_loot_manager_screen,
         view::ICON_TRASH},
        {"payloads",
         "Payloads",
         "User payload manifests, argument forms, runner and autosaving script/manifest editor.",
         platform::Capability::Filesystem,
         false,
         false,
         {},
         &screen::create_payload_screen,
         view::ICON_TERMINAL},
        {"automation",
         "Automation",
         "Scheduled payload toggle, webhook URL, run-due-now and webhook test.",
         platform::Capability::Filesystem,
         false,
         false,
         {},
         &screen::create_automation_screen,
         view::ICON_ARROW_CLOCKWISE},
        {"webui",
         "WebUI remote",
         "Authenticated WebUI: status, logs, loot, live screen, virtual keypad (off by default).",
         platform::Capability::Filesystem,
         false,
         false,
         {},
         &screen::create_webui_screen,
         view::ICON_SERVER},
    };
    return rows;
}

} // namespace catalog
} // namespace model
