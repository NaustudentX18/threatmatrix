/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "../../view/ui_const.h"
#include "../module_catalog.h"

#include "catalog_scripts.h"
#include "tool_module_screen.h"

namespace model {
namespace catalog {

const std::vector<ModuleDescriptor>& controls() {
    static const std::vector<ModuleDescriptor> rows = {
        {"ctl-all-on", "All radios ON", "Unblock rfkill and bring uplink, USB Wi-Fi adapter and Bluetooth up.",
         platform::Capability::Filesystem, false, true, radio_ctl("all-on"),
         &screen::create_tool_module_screen, view::ICON_POWER},
        {"ctl-all-off", "ALL radios OFF", "Turn off Bluetooth, Wi-Fi adapters and uplink, then block all radios.",
         platform::Capability::Filesystem, false, true, radio_ctl("all-off"),
         &screen::create_tool_module_screen, view::ICON_POWER},
        {"ctl-wifi-on", "Wi-Fi adapter ON", "Unblock and bring the dedicated USB Wi-Fi adapter up.",
         platform::Capability::Filesystem, false, true, radio_ctl("wifi-adapter-on"),
         &screen::create_tool_module_screen, view::ICON_WIFI_HIGH},
        {"ctl-wifi-off", "Wi-Fi adapter OFF", "Stop monitor mode and bring the dedicated Wi-Fi adapter down.",
         platform::Capability::Filesystem, false, true, radio_ctl("wifi-adapter-off"),
         &screen::create_tool_module_screen, view::ICON_WIFI_SLASH},
        {"ctl-wifi-reset", "Wi-Fi adapter reset", "Stop monitor mode, link down/up and restore the USB adapter.",
         platform::Capability::Filesystem, false, true, radio_ctl("wifi-adapter-reset"),
         &screen::create_tool_module_screen, view::ICON_ARROW_CLOCKWISE},
        {"ctl-monitor-on", "Monitor mode ON", "Put the dedicated Wi-Fi adapter into monitor mode.",
         platform::Capability::Filesystem, false, true, radio_ctl("monitor-on"),
         &screen::create_tool_module_screen, view::ICON_EYE},
        {"ctl-monitor-off", "Monitor mode OFF", "Remove monitor VIFs and restore the dedicated adapter to managed.",
         platform::Capability::Filesystem, false, true, radio_ctl("monitor-off"),
         &screen::create_tool_module_screen, view::ICON_EYE_SLASH},
        {"ctl-uplink-on", "Uplink Wi-Fi ON", "Bring the default-route Wi-Fi link (wlan0) up.",
         platform::Capability::Filesystem, false, true, radio_ctl("uplink-on"),
         &screen::create_tool_module_screen, view::ICON_WIFI_HIGH},
        {"ctl-uplink-off", "Uplink Wi-Fi OFF", "Bring the default-route Wi-Fi link down (cuts SSH/network).",
         platform::Capability::Filesystem, false, true, radio_ctl("uplink-off"),
         &screen::create_tool_module_screen, view::ICON_WIFI_SLASH},
        {"ctl-rfkill-on", "Wi-Fi rfkill ON", "Unblock both Wi-Fi radios with rfkill.",
         platform::Capability::Filesystem, false, true, radio_ctl("wifi-rfkill-on"),
         &screen::create_tool_module_screen, view::ICON_LOCK_OPEN},
        {"ctl-rfkill-off", "Wi-Fi rfkill OFF", "Block both Wi-Fi radios with rfkill.",
         platform::Capability::Filesystem, false, true, radio_ctl("wifi-rfkill-off"),
         &screen::create_tool_module_screen, view::ICON_LOCK},
        {"ctl-bt-on", "Bluetooth ON", "Unblock, power on and enable LE on the Bluetooth adapter.",
         platform::Capability::Filesystem, false, true, radio_ctl("bt-on"),
         &screen::create_tool_module_screen, view::ICON_BLUETOOTH},
        {"ctl-bt-off", "Bluetooth OFF", "Power off the Bluetooth adapter and rfkill-block Bluetooth.",
         platform::Capability::Filesystem, false, true, radio_ctl("bt-off"),
         &screen::create_tool_module_screen, view::ICON_BLUETOOTH},
        {"ctl-cleanup", "Cleanup jobs", "Stop leftover airodump/aireplay/tcpdump/tshark/hostapd/dnsmasq processes.",
         platform::Capability::Filesystem, false, true, radio_ctl("cleanup-jobs"),
         &screen::create_tool_module_screen, view::ICON_TRASH},
        {"ctl-status", "Radios status", "Show Wi-Fi interfaces, monitor/channel state, links, rfkill, Bluetooth and USB.",
         platform::Capability::Filesystem, false, true, radio_ctl("status"),
         &screen::create_tool_module_screen, view::ICON_LIST},
    };
    return rows;
}

} // namespace catalog
} // namespace model
