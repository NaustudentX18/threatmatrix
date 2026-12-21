/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "../../view/ui_const.h"
#include "../module_catalog.h"

#include "ble_scan_screen.h"
#include "tool_module_screen.h"

namespace model {
namespace catalog {

const std::vector<ModuleDescriptor>& bluetooth() {
    static const std::vector<ModuleDescriptor> rows = {
        {"ble-scan", "BLE Scanner", "Scan BLE devices (btmgmt, 8s); list with RSSI, save CSV/JSONL.",
         platform::Capability::Filesystem, false, false, {}, &screen::create_ble_scan_screen, view::ICON_BLUETOOTH},
        {"bluetooth-version", "BlueZ version", "Show the installed bluetoothctl version.",
         platform::Capability::Filesystem, false, false, {"bluetoothctl", "--version"},
         &screen::create_tool_module_screen, view::ICON_INFO_CIRCLE},
        {"bluetooth-show", "Adapter info", "bluetoothctl show.",
         platform::Capability::Filesystem, false, false, {"bluetoothctl", "show"},
         &screen::create_tool_module_screen, view::ICON_BLUETOOTH},
        {"bluetooth-on", "BT power ON", "rfkill unblock, bring hci0 up, power on + LE.",
         platform::Capability::Filesystem, false, true,
         {"/bin/sh", "-c", "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; rfkill unblock bluetooth 2>&1; hciconfig hci0 up 2>&1; btmgmt power on 2>&1; btmgmt le on 2>&1; btmgmt info 2>&1"},
         &screen::create_tool_module_screen, view::ICON_POWER},
        {"bluetooth-off", "BT power OFF", "btmgmt power off and hci0 down.",
         platform::Capability::Filesystem, false, true,
         {"/bin/sh", "-c", "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; btmgmt power off 2>&1; hciconfig hci0 down 2>&1; true"},
         &screen::create_tool_module_screen, view::ICON_POWER},
        {"bluetooth-classic-scan", "Classic BT scan", "hcitool scan (inquiry) for classic devices.",
         platform::Capability::Filesystem, false, true, {"hcitool", "scan"},
         &screen::create_tool_module_screen, view::ICON_BLUETOOTH},
    };
    return rows;
}

} // namespace catalog
} // namespace model
