/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "../../view/ui_const.h"
#include "../module_catalog.h"

#include "tool_module_screen.h"

namespace model {
namespace catalog {

const std::vector<ModuleDescriptor>& system() {
    static const std::vector<ModuleDescriptor> rows = {
        {"sys-info", "System info", "Kernel, OS, memory and storage.", platform::Capability::Filesystem,
         false, false,
         {"/bin/sh", "-c", "uname -a; echo; head -4 /etc/os-release; echo; free -m; echo; df -h / /home 2>/dev/null"},
         &screen::create_tool_module_screen, view::ICON_INFO_CIRCLE},
        {"sys-tools", "Security tools", "List installed/missing tooling with package hints.",
         platform::Capability::Filesystem, false, false,
         {"/bin/sh", "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; for b in iw nmap tcpdump tshark aircrack-ng airmon-ng airodump-ng aireplay-ng wifite kismet mdk4 hcxdumptool hcxpcapngtool hostapd dnsmasq bluez btmgmt bluetoothctl hciconfig hcitool gatttool responder smbclient arp-scan gpsd gpsmon flashrom i2cdetect gpiodetect ir-ctl python3 curl; do if command -v \"$b\" >/dev/null 2>&1; then printf '  ok   %s\\n' \"$b\"; else printf '  MISS %s\\n' \"$b\"; fi; done"},
         &screen::create_tool_module_screen, view::ICON_TOOLBOX},
        {"sys-install-tools", "Install tools",
         "Install mdk4, hcxtools, responder, smbclient, gpsd-clients, bettercap (network required).",
         platform::Capability::Filesystem, false, true,
         {"/bin/sh", "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; export DEBIAN_FRONTEND=noninteractive;"
          "apt-get update 2>&1 | tail -3; "
          "for p in mdk4 hcxtools responder smbclient gpsd-clients bettercap; do "
          "echo \"== installing $p\"; apt-get install -y --no-install-recommends \"$p\" 2>&1 | tail -3; done"},
         &screen::create_tool_module_screen, view::ICON_DOWNLOAD},
        {"sys-report", "Loot report",
         "Generate a Markdown report with sizes and SHA-256 of all loot files.",
         platform::Capability::Filesystem, false, false,
         {"/bin/sh", "-c",
          "D=\"$HOME/.local/share/threatmatrix/loot\"; mkdir -p \"$D\"; OUT=\"$D/report_$(date +%Y%m%d_%H%M%S).md\"; "
          "{ echo \"# Threat Matrix loot report\"; echo; echo \"Generated: $(date -Is)\"; echo; echo \"| File | Bytes | SHA-256 |\"; echo \"| --- | --- | --- |\"; "
          "find \"$D\" -type f ! -name \"report_*.md\" -printf \"%P\\n\" 2>/dev/null | sort | while read -r f; do s=$(stat -c %s \"$D/$f\" 2>/dev/null); h=$(sha256sum \"$D/$f\" 2>/dev/null | awk '{print $1}'); echo \"| $f | $s | $h |\"; done; } > \"$OUT\"; "
          "echo \"Saved $OUT\"; echo; head -30 \"$OUT\""},
         &screen::create_tool_module_screen, view::ICON_FILE_TEXT},
        {"sys-gps", "GPS status", "gpsd service + serial/GPS devices.", platform::Capability::Filesystem,
         false, false,
         {"/bin/sh", "-c", "systemctl status gpsd --no-pager 2>&1 | head -12; echo; ls -l /dev/ttyS* /dev/serial* /dev/ttyUSB* /dev/ttyACM* 2>/dev/null"},
         &screen::create_tool_module_screen, view::ICON_GPS},
        {"sys-wordlist", "Download wordlist",
         "Download rockyou.txt (~140 MB) to the Threat Matrix data dir for WPA cracking.",
         platform::Capability::Filesystem, false, false,
         {"/bin/sh", "-c",
          "D=\"${XDG_DATA_HOME:-$HOME/.local/share}/threatmatrix/wordlists\"; mkdir -p \"$D\" || exit 1; "
          "OUT=\"$D/rockyou.txt\"; PART=\"$D/rockyou.txt.part\"; "
          "if [ -s \"$OUT\" ]; then echo \"wordlist present: $OUT\"; ls -lh \"$OUT\"; exit 0; fi; "
          "echo \"Downloading rockyou.txt ...\"; "
          "curl -fL --max-time 300 --connect-timeout 60 -o \"$PART\" "
          "'https://github.com/brannondorsey/naive-hashcat/releases/download/data/rockyou.txt' || "
          "{ rm -f \"$PART\"; echo 'download failed'; exit 1; }; "
          "mv \"$PART\" \"$OUT\" && chmod 600 \"$OUT\" && ls -lh \"$OUT\""},
         &screen::create_tool_module_screen, view::ICON_DOWNLOAD},
    };
    return rows;
}

} // namespace catalog
} // namespace model
