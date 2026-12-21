/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "catalog_scripts.h"

#include <vector>

namespace model {
namespace catalog {

const char* kMonitorOnScript =
    "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
    "UP=$(ip route show default 2>/dev/null | awk '{print $5; exit}'); "
    "IF=\"\"; for d in /sys/class/net/*; do n=${d##*/}; [ \"$n\" = \"$UP\" ] && continue; "
    "[ -e \"$d/wireless\" ] || [ -e \"$d/phy80211\" ] || continue; IF=$n; break; done; "
    "if [ -z \"$IF\" ]; then echo 'No dedicated (non-uplink) Wi-Fi radio found; attach wlan1/dongle.'; exit 1; fi; "
    "echo \"Interface: $IF\"; ip link set \"$IF\" up 2>/dev/null || true; timeout 10 airmon-ng start \"$IF\" 2>&1; "
    "ip link set \"${IF}mon\" up 2>/dev/null || true; timeout 5 iw dev 2>/dev/null | grep -E 'Interface|type'; true";

const char* kMonitorOffScript =
    "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
    "UP=$(ip route show default 2>/dev/null | awk '{print $5; exit}'); "
    "IF=\"\"; for d in /sys/class/net/*; do n=${d##*/}; [ \"$n\" = \"$UP\" ] && continue; "
    "[ -e \"$d/wireless\" ] || [ -e \"$d/phy80211\" ] || continue; IF=$n; break; done; "
    "for m in \"${IF}mon\" mon0 mon1; do [ -n \"$IF\" ] || break; "
    "timeout 5 ip link del \"$m\" 2>/dev/null && echo \"removed $m\"; timeout 10 airmon-ng stop \"$m\" >/dev/null 2>&1; done; "
    "[ -n \"$IF\" ] && ip link set \"$IF\" up 2>/dev/null; timeout 5 iw dev 2>/dev/null; true";

const char* kRogueApScript =
    "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
    "UP=$(ip route show default 2>/dev/null | awk '{print $5; exit}'); "
    "IF=\"\"; for d in /sys/class/net/*; do n=${d##*/}; [ \"$n\" = \"$UP\" ] && continue; "
    "[ -e \"$d/wireless\" ] || [ -e \"$d/phy80211\" ] || continue; IF=$n; break; done; "
    "if [ -z \"$IF\" ]; then echo 'No dedicated (non-uplink) Wi-Fi radio found.'; exit 1; fi; "
    "command -v hostapd >/dev/null 2>&1 || { echo 'hostapd not installed (apt install hostapd dnsmasq-base)'; exit 1; }; "
    "cfg=$(mktemp); printf 'driver=nl80211\\ninterface=%s\\nssid=Free WiFi\\nchannel=6\\nhw_mode=g\\nauth_algs=1\\n' \"$IF\" > \"$cfg\"; "
    "ip addr replace 192.168.4.1/24 dev \"$IF\" 2>/dev/null; ip link set \"$IF\" up; "
    "dns=$(mktemp); printf 'interface=%s\\nbind-interfaces\\nexcept-interface=lo\\nno-resolv\\ndhcp-authoritative\\ndhcp-range=192.168.4.10,192.168.4.50,255.255.255.0,12h\\ndhcp-option=3,192.168.4.1\\ndhcp-option=6,192.168.4.1\\naddress=/#/192.168.4.1\\n' \"$IF\" > \"$dns\"; "
    "echo \"open AP 'Free WiFi' on $IF @ 192.168.4.1 (captive DNS)\"; hostapd \"$cfg\" & dnsmasq -C \"$dns\" -d & wait";

std::vector<std::string> radio_ctl(const char* action) {
    return {"/bin/sh", "/usr/share/threatmatrix/scripts/radio-ctl.sh", action};
}

} // namespace catalog
} // namespace model
