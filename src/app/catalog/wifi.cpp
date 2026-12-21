/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "../../view/ui_const.h"
#include "../module_catalog.h"

#include "wifi_scan_screen.h"
#include "wifi_monitor_screen.h"
#include "injection_test_screen.h"
#include "wifi_attack_screen.h"
#include "wps_attack_screen.h"
#include "handshake_crack_screen.h"
#include "probe_sniffer_screen.h"
#include "packet_monitor_screen.h"
#include "wifi_guardian_screen.h"
#include "wardrive_screen.h"
#include "evil_portal_screen.h"
#include "tool_module_screen.h"

#include "catalog_scripts.h"

namespace model {
namespace catalog {

const std::vector<ModuleDescriptor>& wifi() {
    static const std::vector<ModuleDescriptor> rows = {
        {"wifi-scan",
         "Scan networks",
         "Live AP scan: SSID, BSSID, channel, signal, security; saves CSV/JSONL.",
         platform::Capability::WifiMonitor,
         false,
         false,
         {},
         &screen::create_wifi_scan_screen,
         view::ICON_WIFI_HIGH},
        {"wifi-monitor",
         "Wi-Fi Monitor",
         "Dual-band monitor-mode airodump-ng capture (2.4/5 GHz) on the dedicated radio with live AP/client "
         "list and .cap/.csv loot.",
         platform::Capability::WifiMonitor,
         false,
         false,
         {},
         &screen::create_wifi_monitor_screen,
         view::ICON_WIFI_HIGH},
        {"wifi-injection-test",
         "Injection test",
         "Run aireplay-ng --test on the dedicated radio; unlocks active Wi-Fi attacks on success.",
         platform::Capability::WifiMonitor,
         true,
         false,
         {},
         &screen::create_injection_test_screen,
         view::ICON_BOLT},
        {"wifi-attack",
         "Wi-Fi attack",
         "Deauth, beacon spam and auth flood on a selected AP (needs verified injection).",
         platform::Capability::WifiInject,
         true,
         false,
         {},
         &screen::create_wifi_attack_screen,
         view::ICON_LIGHTNING},
        {"wifi-wps-attack",
         "WPS PIN attack",
         "Reaver WPS PIN attack against a WPS-capable AP; recovered PIN/PSK saved to loot.",
         platform::Capability::WifiInject,
         true,
         false,
         {},
         &screen::create_wps_attack_screen,
         view::ICON_KEY},
        {"wifi-handshake-crack",
         "Handshake capture + crack",
         "Capture a WPA handshake (airodump + deauth kick) and crack it with aircrack-ng against a wordlist.",
         platform::Capability::WifiInject,
         true,
         false,
         {},
         &screen::create_handshake_crack_screen,
         view::ICON_HANDSHAKE},
        {"wifi-probe",
         "Probe sniffer",
         "Passive probe-request sniffer across all PHY bands/channels, grouped by source MAC; CSV in loot.",
         platform::Capability::WifiMonitor,
         false,
         false,
         {},
         &screen::create_probe_sniffer_screen,
         view::ICON_RADAR},
        {"wifi-packet-monitor",
         "Packet monitor",
         "Live passive 802.11 frame counters by type and channel across 2.4/5/6 GHz PHY channels.",
         platform::Capability::WifiMonitor,
         false,
         false,
         {},
         &screen::create_packet_monitor_screen,
         view::ICON_PACKET},
        {"wifi-guardian",
         "WiFi Guardian",
         "Detect deauth/disassoc floods across all PHY bands/channels in monitor mode; alerts CSV in loot.",
         platform::Capability::WifiMonitor,
         false,
         false,
         {},
         &screen::create_wifi_guardian_screen,
         view::ICON_SHIELD},
        {"wifi-wardrive",
         "Wardrive scan",
         "Scan APs and tag with GPS (gpsd) into CSV loot; untagged if no fix.",
         platform::Capability::Filesystem,
         false,
         false,
         {},
         &screen::create_wardrive_screen,
         view::ICON_MAP_PIN},
        {"wifi-info",
         "Interface info",
         "List wireless interfaces and their state.",
         platform::Capability::WifiMonitor,
         false,
         false,
         {"iw", "dev"},
         &screen::create_tool_module_screen,
         view::ICON_INFO_CIRCLE},
        {"wifi-mon-on",
         "Monitor ON",
         "Put the dedicated radio into monitor mode (never the uplink).",
         platform::Capability::WifiMonitor,
         false,
         true,
         {"/bin/sh", "-c", kMonitorOnScript},
         &screen::create_tool_module_screen,
         view::ICON_EYE},
        {"wifi-mon-off",
         "Monitor OFF",
         "Remove monitor VIFs and restore the dedicated radio.",
         platform::Capability::WifiMonitor,
         false,
         true,
         {"/bin/sh", "-c", kMonitorOffScript},
         &screen::create_tool_module_screen,
         view::ICON_EYE_SLASH},
        {"wifi-evil-portal",
         "Evil Portal",
         "Rogue open AP + captive HTTP login portal, credentials captured to portal/creds.csv.",
         platform::Capability::WifiAp,
         true,
         false,
         {},
         &screen::create_evil_portal_screen,
         view::ICON_DOOR},
        {"wifi-rogue-ap",
         "Rogue AP",
         "Open AP + DHCP/DNS on the dedicated radio (authorized testing only).",
         platform::Capability::WifiAp,
         true,
         true,
         {"/bin/sh", "-c", kRogueApScript},
         &screen::create_tool_module_screen,
         view::ICON_BROADCAST},
        {"wifi-handshake",
         "Handshake tool",
         "Assess EAPOL M1-M4 quality in loot captures and convert to hashcat .22000 with hcxpcapngtool.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
          "D=\"$HOME/.local/share/threatmatrix/loot\"; found=0; "
          "for f in $(find \"$D\" -type f \\( -name '*.cap' -o -name '*.pcap' -o -name '*.pcapng' \\) "
          "2>/dev/null | sort); do found=1; "
          "echo \"== $(basename \"$f\")\"; "
          "msgs=$(tshark -r \"$f\" -Y eapol -T fields -e eapol.keydes.msgnr 2>/dev/null | tr '\\n' ' '); "
          "echo \"EAPOL message numbers: ${msgs:-none}\"; "
          "n1=$(printf '%s\\n' $msgs | grep -c '^1$' || true); n2=$(printf '%s\\n' $msgs | grep -c '^2$' || "
          "true); "
          "n3=$(printf '%s\\n' $msgs | grep -c '^3$' || true); n4=$(printf '%s\\n' $msgs | grep -c '^4$' || "
          "true); "
          "echo \"M1=$n1 M2=$n2 M3=$n3 M4=$n4\"; "
          "if [ \"$n1\" -gt 0 ] && [ \"$n2\" -gt 0 ] && [ \"$n3\" -gt 0 ] && [ \"$n4\" -gt 0 ]; then echo "
          "\"quality: full 4-way handshake\"; "
          "elif [ \"$n1\" -gt 0 ] && [ \"$n2\" -gt 0 ]; then echo \"quality: partial handshake\"; else echo "
          "\"quality: weak\"; fi; "
          "if command -v hcxpcapngtool >/dev/null 2>&1; then out=\"${f%.*}.22000\"; hcxpcapngtool -o "
          "\"$out\" \"$f\" 2>&1 | tail -4; [ -s \"$out\" ] && echo \"hashcat 22000: $out\"; "
          "else echo \"hcxpcapngtool missing (System > Install tools)\"; fi; done; "
          "[ \"$found\" = 1 ] || echo \"No capture files in loot yet\""},
         &screen::create_tool_module_screen,
         view::ICON_HANDSHAKE},
        {"wifi-radio-list",
         "Radios (rfkill)",
         "Show radio block/unblock state.",
         platform::Capability::Filesystem,
         false,
         false,
         {"rfkill", "list"},
         &screen::create_tool_module_screen,
         view::ICON_LIST},
    };
    return rows;
}

} // namespace catalog
} // namespace model
