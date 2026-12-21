/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "module_registry.h"

#include "about_screen.h"
#include "ble_scan_screen.h"
#include "evil_portal_screen.h"
#include "host_scan_screen.h"
#include "loot_screen.h"
#include "injection_test_screen.h"
#include "matrix_screen.h"
#include "packet_monitor_screen.h"
#include "probe_sniffer_screen.h"
#include "settings_screen.h"
#include "terminal_screen.h"
#include "tool_module_screen.h"
#include "user_scripts.h"
#include "wifi_attack_screen.h"
#include "wardrive_screen.h"
#include "wifi_guardian_screen.h"
#include "wifi_monitor_screen.h"
#include "wifi_scan_screen.h"
#include "wps_attack_screen.h"
#include "handshake_crack_screen.h"

#include "module_catalog.h"
#include "../view/ui_const.h"

#include <cctype>
#include <memory>
#include <utility>

namespace model {
namespace {

std::unique_ptr<screen::BaseScreen> create_settings_screen(screen::ShellContext& context) {
    return std::make_unique<screen::SettingsScreen>(context);
}

std::unique_ptr<screen::BaseScreen> create_about_screen(screen::ShellContext& context) {
    return std::make_unique<screen::AboutScreen>(context);
}

std::unique_ptr<screen::BaseScreen> create_terminal_screen(screen::ShellContext& context) {
    return std::make_unique<screen::TerminalScreen>(context);
}

std::unique_ptr<screen::BaseScreen> create_loot_shell_entry(screen::ShellContext& context) {
    return screen::create_loot_screen(context);
}

// Basename of a path, used as the stable id/title for a discovered user script.
std::string script_basename(const std::string& path) {
    const std::size_t slash = path.find_last_of('/');
    return slash == std::string::npos ? path : path.substr(slash + 1);
}

} // namespace

bool module_matches_filter(const ModuleDescriptor& module, const std::string& filter) {
    if (filter.empty()) {
        return true;
    }
    auto lower = [](std::string text) {
        for (auto& ch : text) {
            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        }
        return text;
    };
    return lower(module.title).find(lower(filter)) != std::string::npos;
}

// The single place where implemented modules and shell destinations are
// registered. Category rows live in per-category files under src/app/catalog/;
// this aggregator only orders them and appends discovered user scripts.
//
// Command-backed tools are pure data: one ModuleDescriptor with an argv is all
// it takes to add a tool. User scripts are discovered at start-up, so dropping
// an executable into the scripts directory makes it appear without a rebuild.
const std::vector<CategoryDescriptor>& module_catalog() {
    static const std::vector<CategoryDescriptor> catalog = [] {
        std::vector<CategoryDescriptor> categories;
        categories.push_back({"wifi", "Wi-Fi", catalog::wifi(), view::ICON_WIFI_HIGH});
        categories.push_back({"bluetooth", "Bluetooth", catalog::bluetooth(), view::ICON_BLUETOOTH});
        categories.push_back({"network", "Network", catalog::network(), view::ICON_NET});
        categories.push_back({"signal", "Signal", catalog::signal(), view::ICON_WAVE});
        categories.push_back({"hardware", "Hardware I/O", catalog::hardware(), view::ICON_CHIP});
        categories.push_back({"system", "System", catalog::system(), view::ICON_TOOLBOX});
        categories.push_back({"controls", "Controls", catalog::controls(), view::ICON_POWER});
        categories.push_back({"workflow", "Workflow", catalog::workflow(), view::ICON_SERVER});

        // User-provided scripts appear here without a rebuild.
        const std::vector<std::string> scripts = platform::scan_user_scripts(platform::user_scripts_dir());
        if (!scripts.empty()) {
            std::vector<ModuleDescriptor> modules;
            modules.reserve(scripts.size());
            for (const auto& script : scripts) {
                const std::string name = script_basename(script);
                modules.push_back({name,
                                   name,
                                   "User script.",
                                   platform::Capability::Filesystem,
                                   false,
                                   false,
                                   {script},
                                   &screen::create_tool_module_screen,
                                   ""});
            }
            categories.push_back({"scripts", "User scripts", std::move(modules), view::ICON_SERVER});
        }

        return categories;
    }();
    return catalog;
}

const std::vector<ShellEntry>& shell_entries() {
    static const std::vector<ShellEntry> entries = {
        {"loot",
         "Loot",
         "Browse saved scan/capture files with preview.",
         &create_loot_shell_entry,
         view::ICON_FILE_TEXT},
        {"settings",
         "Settings",
         "Brightness, screen timeout, colour mode, rotation.",
         &create_settings_screen,
         view::ICON_SETTINGS},
        {"about",
         "About",
         "Version, attribution, armed modules, regulatory notice.",
         &create_about_screen,
         view::ICON_INFO_CIRCLE},
        {"terminal",
         "Terminal",
         "Run shell commands in-session; a leading sudo runs them as root.",
         &create_terminal_screen,
         view::ICON_TERMINAL},
    };
    return entries;
}

} // namespace model
