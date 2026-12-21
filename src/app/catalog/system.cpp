/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "../../view/ui_const.h"
#include "../module_catalog.h"

#include "radio_test_screen.h"
#include "tool_module_screen.h"

namespace model {
namespace catalog {

const std::vector<ModuleDescriptor>& system() {
    static const std::vector<ModuleDescriptor> rows = {
        {"sys-info",
         "System info",
         "Kernel, OS, memory and storage.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "uname -a; echo; head -4 /etc/os-release; echo; free -m; echo; df -h / /home 2>/dev/null"},
         &screen::create_tool_module_screen,
         view::ICON_INFO_CIRCLE},
        {"sys-tools",
         "Security tools",
         "List installed/missing tooling with package hints.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; for b in iw nmap tcpdump tshark "
          "aircrack-ng airmon-ng airodump-ng aireplay-ng wifite kismet mdk4 hcxdumptool hcxpcapngtool "
          "hostapd dnsmasq bluez btmgmt bluetoothctl hciconfig hcitool gatttool responder smbclient arp-scan "
          "gpsd gpsmon flashrom i2cdetect gpiodetect ir-ctl python3 curl; do if command -v \"$b\" >/dev/null "
          "2>&1; then printf '  ok   %s\\n' \"$b\"; else printf '  MISS %s\\n' \"$b\"; fi; done"},
         &screen::create_tool_module_screen,
         view::ICON_TOOLBOX},
        {"sys-install-tools",
         "Install tools",
         "Install mdk4, hcxtools, responder, smbclient, gpsd-clients, bettercap (network required).",
         platform::Capability::Filesystem,
         false,
         true,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; export DEBIAN_FRONTEND=noninteractive;"
          "apt-get update 2>&1 | tail -3; "
          "for p in mdk4 hcxtools responder smbclient gpsd-clients bettercap; do "
          "echo \"== installing $p\"; apt-get install -y --no-install-recommends \"$p\" 2>&1 | tail -3; "
          "done"},
         &screen::create_tool_module_screen,
         view::ICON_DOWNLOAD},
        {"sys-report",
         "Loot report",
         "Generate a Markdown report with sizes and SHA-256 of all loot files.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "D=\"${XDG_DATA_HOME:-$HOME/.local/share}/threatmatrix/loot\"; mkdir -p \"$D\"; "
          "OUT=\"$D/report_$(date +%Y%m%d_%H%M%S).md\"; "
          "{ echo \"# Threat Matrix loot report\"; echo; echo \"Generated: $(date -Is)\"; echo; echo \"| "
          "File | Bytes | SHA-256 |\"; echo \"| --- | --- | --- |\"; "
          "find \"$D\" -type f ! -name \"report_*.md\" -printf \"%P\\n\" 2>/dev/null | sort | while read -r "
          "f; do s=$(stat -c %s \"$D/$f\" 2>/dev/null); h=$(sha256sum \"$D/$f\" 2>/dev/null | awk '{print "
          "$1}'); echo \"| $f | $s | $h |\"; done; } > \"$OUT\"; "
          "echo \"Saved $OUT\"; echo; head -30 \"$OUT\""},
         &screen::create_tool_module_screen,
         view::ICON_FILE_TEXT},
        {"sys-dmesg",
         "Kernel log",
         "Last 60 kernel messages (dmesg).",
         platform::Capability::Filesystem,
         false,
         true,
         {"/bin/sh", "-c", "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; dmesg 2>&1 | tail -60"},
         &screen::create_tool_module_screen,
         view::ICON_FILE_TEXT},
        {"sys-journal",
         "App journal",
         "Last 50 user journal lines (APPLaunch/threatmatrix).",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; journalctl --user -n 50 --no-pager 2>&1 | "
          "tail -50"},
         &screen::create_tool_module_screen,
         view::ICON_LIST},
        {"sys-radio-test",
         "Radio test",
         "Capability matrix with real probes (ENTER re-probes); shows observed hardware detail.",
         platform::Capability::Filesystem,
         false,
         false,
         {},
         &screen::create_radio_test_screen,
         view::ICON_RADAR},
        {"sys-update-check",
         "Update: check staged",
         "Inspect a staged .deb in the updates directory (package/arch/version) without installing.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; U=${SUDO_UID:-$(id -u)}; H=$(getent passwd "
          "\"$U\" | cut -d: -f6); D=\"${XDG_DATA_HOME:-$H/.local/share}/threatmatrix/updates\"; mkdir -p "
          "\"$D\"; F=$(ls -1t \"$D\"/threatmatrix_*_arm64.deb 2>/dev/null | head -1); "
          "if [ -z \"$F\" ]; then echo \"No staged update in $D\"; echo \"Stage: cp "
          "threatmatrix_<ver>_rev1_arm64.deb $D/\"; exit 0; fi; "
          "echo \"Staged: $F\"; ls -l \"$F\"; dpkg-deb -f \"$F\" Package Version Architecture Maintainer "
          "2>&1; "
          "if [ -f \"$F.sha256\" ]; then echo '== sha256 sidecar =='; sha256sum \"$F\"; cat \"$F.sha256\"; "
          "else echo 'no .sha256 sidecar (will be shown before install)'; sha256sum \"$F\"; fi"},
         &screen::create_tool_module_screen,
         view::ICON_DOWNLOAD},
        {"sys-update-install",
         "Update: install staged",
         "Verify package name/arch then dpkg -i the staged .deb (does not reboot; restart APPLaunch after).",
         platform::Capability::Filesystem,
         false,
         true,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; U=${SUDO_UID:-$(id -u)}; H=$(getent passwd "
          "\"$U\" | cut -d: -f6); D=\"${XDG_DATA_HOME:-$H/.local/share}/threatmatrix/updates\"; F=$(ls -1t "
          "\"$D\"/threatmatrix_*_arm64.deb 2>/dev/null | head -1); "
          "[ -n \"$F\" ] || { echo 'No staged update .deb found'; exit 0; }; "
          "PKG=$(dpkg-deb -f \"$F\" Package 2>/dev/null); VER=$(dpkg-deb -f \"$F\" Version 2>/dev/null); "
          "ARCH=$(dpkg-deb -f \"$F\" Architecture 2>/dev/null); "
          "echo \"Staged: $PKG $VER $ARCH ($F)\"; "
          "[ \"$PKG\" = threatmatrix ] || { echo 'REFUSED: wrong package name'; exit 1; }; "
          "[ \"$ARCH\" = arm64 ] || { echo 'REFUSED: wrong architecture'; exit 1; }; "
          "dpkg-deb -c \"$F\" 2>/dev/null | grep -q './usr/bin/threatmatrix' || { echo 'REFUSED: package "
          "missing binary'; exit 1; }; "
          "SHA_OK=1; if [ -f \"$F.sha256\" ]; then grep -q \"$(sha256sum \"$F\" | awk '{print $1}')\" "
          "\"$F.sha256\" || SHA_OK=0; fi; "
          "[ \"$SHA_OK\" = 1 ] || { echo 'REFUSED: sha256 sidecar mismatch'; exit 1; }; "
          "dpkg -i \"$F\" 2>&1 | tail -8; echo 'Installed. Restart APPLaunch: systemctl --user restart "
          "APPLaunch.service'; rm -f \"$F\" \"$F.sha256\""},
         &screen::create_tool_module_screen,
         view::ICON_DOWNLOAD},
        {"sys-gps",
         "GPS status",
         "gpsd service + serial/GPS devices.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "systemctl status gpsd --no-pager 2>&1 | head -12; echo; ls -l /dev/ttyS* /dev/serial* "
          "/dev/ttyUSB* /dev/ttyACM* 2>/dev/null"},
         &screen::create_tool_module_screen,
         view::ICON_GPS},
        {"sys-wordlist",
         "Download wordlist",
         "Download rockyou.txt (~140 MB) to the Threat Matrix data dir for WPA cracking.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "D=\"${XDG_DATA_HOME:-$HOME/.local/share}/threatmatrix/wordlists\"; mkdir -p \"$D\" || exit 1; "
          "OUT=\"$D/rockyou.txt\"; PART=\"$D/rockyou.txt.part\"; "
          "if [ -s \"$OUT\" ]; then echo \"wordlist present: $OUT\"; ls -lh \"$OUT\"; exit 0; fi; "
          "echo \"Downloading rockyou.txt ...\"; "
          "curl -fL --max-time 300 --connect-timeout 60 -o \"$PART\" "
          "'https://github.com/brannondorsey/naive-hashcat/releases/download/data/rockyou.txt' || "
          "{ rm -f \"$PART\"; echo 'download failed'; exit 1; }; "
          "mv \"$PART\" \"$OUT\" && chmod 600 \"$OUT\" && ls -lh \"$OUT\""},
         &screen::create_tool_module_screen,
         view::ICON_DOWNLOAD},
    };
    return rows;
}

} // namespace catalog
} // namespace model
