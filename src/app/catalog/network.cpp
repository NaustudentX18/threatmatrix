/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "../../view/ui_const.h"
#include "../module_catalog.h"

#include "host_scan_screen.h"
#include "tool_module_screen.h"

namespace model {
namespace catalog {

const std::vector<ModuleDescriptor>& network() {
    static const std::vector<ModuleDescriptor> rows = {
        {"host-scan", "Host scan", "nmap ping sweep of the active subnet, host table, then fast port scan per host.",
         platform::Capability::Filesystem, false, false, {}, &screen::create_host_scan_screen, view::ICON_NET},
        {"net-ifaces", "Interfaces", "ip -br addr", platform::Capability::Filesystem, false, false,
         {"ip", "-br", "addr"}, &screen::create_tool_module_screen, view::ICON_LIST},
        {"net-routes", "Routes", "ip route", platform::Capability::Filesystem, false, false,
         {"ip", "route"}, &screen::create_tool_module_screen, view::ICON_MAP},
        {"net-neigh", "ARP table", "ip neigh", platform::Capability::Filesystem, false, false,
         {"ip", "neigh"}, &screen::create_tool_module_screen, view::ICON_TABLE},
        {"net-arp-scan", "ARP scan LAN", "arp-scan --localnet (root)", platform::Capability::Filesystem,
         false, true, {"arp-scan", "--localnet"}, &screen::create_tool_module_screen, view::ICON_RADAR},
        {"net-ping-gw", "Ping gateway", "ping the default gateway 4x", platform::Capability::Filesystem,
         false, false,
         {"/bin/sh", "-c", "GW=$(ip route show default 2>/dev/null | awk '{print $3; exit}'); echo \"gateway: $GW\"; ping -c 4 \"$GW\""},
         &screen::create_tool_module_screen, view::ICON_PING},
        {"net-public-ip", "Public IP", "curl ifconfig.me", platform::Capability::Filesystem, false, false,
         {"curl", "-s", "--max-time", "5", "https://ifconfig.me"}, &screen::create_tool_module_screen, view::ICON_GLOBE},
        {"net-http-headers", "HTTP headers", "curl -sI https://example.com",
         platform::Capability::Filesystem, false, false,
         {"curl", "-sI", "--max-time", "8", "https://example.com"}, &screen::create_tool_module_screen, view::ICON_BROWSER},
        {"net-dns-config", "DNS config", "Show /etc/resolv.conf", platform::Capability::Filesystem, false,
         false, {"cat", "/etc/resolv.conf"}, &screen::create_tool_module_screen, view::ICON_FILE_TEXT},
        {"net-listen", "Listening ports", "ss -tulpn (root for process names)", platform::Capability::Filesystem,
         false, true, {"ss", "-tulpn"}, &screen::create_tool_module_screen, view::ICON_PLUG},
        {"net-conns", "Active conns", "ss -tunap", platform::Capability::Filesystem, false, true,
         {"ss", "-tunap"}, &screen::create_tool_module_screen, view::ICON_LINK},
        {"net-tcpdump", "Traffic monitor", "Live tcpdump on all interfaces (ESC stop)",
         platform::Capability::Filesystem, false, true, {"tcpdump", "-i", "any", "-nn", "-l"},
         &screen::create_tool_module_screen, view::ICON_ACTIVITY},
    };
    return rows;
}

} // namespace catalog
} // namespace model
