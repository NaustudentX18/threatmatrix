/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "../../view/ui_const.h"
#include "../module_catalog.h"

#include "host_scan_screen.h"
#include "lan_guard_screen.h"
#include "tool_module_screen.h"

namespace model {
namespace catalog {

const std::vector<ModuleDescriptor>& network() {
    static const std::vector<ModuleDescriptor> rows = {
        {"host-scan",
         "Host scan",
         "nmap ping sweep of the active subnet, host table, then fast port scan per host.",
         platform::Capability::Filesystem,
         false,
         false,
         {},
         &screen::create_host_scan_screen,
         view::ICON_NET},
        {"net-ifaces",
         "Interfaces",
         "ip -br addr",
         platform::Capability::Filesystem,
         false,
         false,
         {"ip", "-br", "addr"},
         &screen::create_tool_module_screen,
         view::ICON_LIST},
        {"net-routes",
         "Routes",
         "ip route",
         platform::Capability::Filesystem,
         false,
         false,
         {"ip", "route"},
         &screen::create_tool_module_screen,
         view::ICON_MAP},
        {"net-neigh",
         "ARP table",
         "ip neigh",
         platform::Capability::Filesystem,
         false,
         false,
         {"ip", "neigh"},
         &screen::create_tool_module_screen,
         view::ICON_TABLE},
        {"net-arp-scan",
         "ARP scan LAN",
         "arp-scan --localnet (root)",
         platform::Capability::Filesystem,
         false,
         true,
         {"arp-scan", "--localnet"},
         &screen::create_tool_module_screen,
         view::ICON_RADAR},
        {"net-ping-gw",
         "Ping gateway",
         "ping the default gateway 4x",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "GW=$(ip route show default 2>/dev/null | awk '{print $3; exit}'); echo \"gateway: $GW\"; ping -c "
          "4 \"$GW\""},
         &screen::create_tool_module_screen,
         view::ICON_PING},
        {"net-public-ip",
         "Public IP",
         "curl ifconfig.me",
         platform::Capability::Filesystem,
         false,
         false,
         {"curl", "-s", "--max-time", "5", "https://ifconfig.me"},
         &screen::create_tool_module_screen,
         view::ICON_GLOBE},
        {"net-http-headers",
         "HTTP headers",
         "curl -sI https://example.com",
         platform::Capability::Filesystem,
         false,
         false,
         {"curl", "-sI", "--max-time", "8", "https://example.com"},
         &screen::create_tool_module_screen,
         view::ICON_BROWSER},
        {"net-dns-config",
         "DNS config",
         "Show /etc/resolv.conf",
         platform::Capability::Filesystem,
         false,
         false,
         {"cat", "/etc/resolv.conf"},
         &screen::create_tool_module_screen,
         view::ICON_FILE_TEXT},
        {"net-listen",
         "Listening ports",
         "ss -tulpn (root for process names)",
         platform::Capability::Filesystem,
         false,
         true,
         {"ss", "-tulpn"},
         &screen::create_tool_module_screen,
         view::ICON_PLUG},
        {"net-conns",
         "Active conns",
         "ss -tunap",
         platform::Capability::Filesystem,
         false,
         true,
         {"ss", "-tunap"},
         &screen::create_tool_module_screen,
         view::ICON_LINK},
        {"net-tcpdump",
         "Traffic monitor",
         "Live tcpdump on all interfaces (ESC stop)",
         platform::Capability::Filesystem,
         false,
         true,
         {"tcpdump", "-i", "any", "-nn", "-l"},
         &screen::create_tool_module_screen,
         view::ICON_ACTIVITY},
        {"net-gw-ports",
         "Gateway ports",
         "Top-100 TCP port scan of the default gateway.",
         platform::Capability::Filesystem,
         false,
         true,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; GW=$(ip route show default 2>/dev/null | "
          "awk '{print $3; exit}'); "
          "[ -n \"$GW\" ] || { echo 'no default gateway'; exit 0; }; echo \"gateway $GW\"; "
          "if command -v nmap >/dev/null 2>&1; then nmap -Pn --top-ports 100 -T4 \"$GW\"; else echo 'nmap "
          "not installed'; fi"},
         &screen::create_tool_module_screen,
         view::ICON_RADAR},
        {"net-tls-cert",
         "Gateway TLS cert",
         "TLS certificate subject/issuer/dates/SAN on gateway :443.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; GW=$(ip route show default 2>/dev/null | "
          "awk '{print $3; exit}'); "
          "[ -n \"$GW\" ] || { echo 'no default gateway'; exit 0; }; "
          "timeout 8 openssl s_client -connect \"$GW:443\" -servername \"$GW\" < /dev/null 2>/dev/null | "
          "openssl x509 -noout -subject -issuer -dates -ext subjectAltName 2>&1 || echo 'no TLS service on "
          "gateway:443'"},
         &screen::create_tool_module_screen,
         view::ICON_LOCK},
        {"net-http-gw",
         "Gateway HTTP",
         "HTTP response headers and robots.txt on the gateway.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; GW=$(ip route show default 2>/dev/null | "
          "awk '{print $3; exit}'); "
          "[ -n \"$GW\" ] || { echo 'no default gateway'; exit 0; }; echo \"== http://$GW/\"; "
          "timeout 8 curl -sS -D - -o /dev/null \"http://$GW/\" 2>&1 | head -30; echo; echo \"== "
          "/robots.txt\"; "
          "timeout 8 curl -sS \"http://$GW/robots.txt\" 2>&1 | head -20"},
         &screen::create_tool_module_screen,
         view::ICON_BROWSER},
        {"net-traceroute",
         "Traceroute gateway",
         "traceroute/tracepath to the default gateway (8 hops).",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; GW=$(ip route show default 2>/dev/null | "
          "awk '{print $3; exit}'); "
          "[ -n \"$GW\" ] || { echo 'no default gateway'; exit 0; }; "
          "if command -v traceroute >/dev/null 2>&1; then traceroute -n -m 8 \"$GW\"; "
          "elif command -v tracepath >/dev/null 2>&1; then tracepath -m 8 \"$GW\"; else echo "
          "'traceroute/tracepath not installed'; fi"},
         &screen::create_tool_module_screen,
         view::ICON_MAP},
        {"net-smb-shares",
         "SMB shares",
         "Null-session share listing on the gateway (smbclient -L).",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; GW=$(ip route show default 2>/dev/null | "
          "awk '{print $3; exit}'); "
          "[ -n \"$GW\" ] || { echo 'no default gateway'; exit 0; }; "
          "if command -v smbclient >/dev/null 2>&1; then timeout 10 smbclient -L \"//$GW\" -N 2>&1; "
          "else echo 'smbclient not installed (System > Install tools)'; fi"},
         &screen::create_tool_module_screen,
         view::ICON_SERVER},
        {"net-snmp-walk",
         "SNMP sysDescr",
         "SNMP v1 public system group walk on the gateway.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; GW=$(ip route show default 2>/dev/null | "
          "awk '{print $3; exit}'); "
          "[ -n \"$GW\" ] || { echo 'no default gateway'; exit 0; }; "
          "if command -v snmpwalk >/dev/null 2>&1; then timeout 10 snmpwalk -v1 -c public \"$GW\" system "
          "2>&1 | head -30; "
          "else echo 'snmpwalk not installed (apt install snmp)'; fi"},
         &screen::create_tool_module_screen,
         view::ICON_ACTIVITY},
        {"net-mdns-browse",
         "mDNS browse",
         "avahi-browse all services (needs avahi-utils).",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
          "if command -v avahi-browse >/dev/null 2>&1; then timeout 8 avahi-browse -art 2>&1 | head -50; "
          "else echo 'avahi-browse not installed (apt install avahi-utils)'; fi"},
         &screen::create_tool_module_screen,
         view::ICON_RADAR},
        {"net-pcap-summary",
         "PCAP summary",
         "capinfos summary of the newest loot capture (.cap/.pcap/.pcapng).",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
          "D=\"$HOME/.local/share/threatmatrix/loot\"; "
          "F=$(find \"$D\" -type f \\( -name '*.cap' -o -name '*.pcap' -o -name '*.pcapng' \\) -printf '%T@ "
          "%p\\n' 2>/dev/null | sort -n | tail -1 | cut -d' ' -f2-); "
          "[ -n \"$F\" ] || { echo 'No capture files in loot'; exit 0; }; echo \"== $F\"; capinfos \"$F\" "
          "2>&1"},
         &screen::create_tool_module_screen,
         view::ICON_FILE_TEXT},
        {"net-pcap-proto",
         "PCAP protocols",
         "tshark protocol hierarchy of the newest loot capture.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
          "D=\"$HOME/.local/share/threatmatrix/loot\"; "
          "F=$(find \"$D\" -type f \\( -name '*.cap' -o -name '*.pcap' -o -name '*.pcapng' \\) -printf '%T@ "
          "%p\\n' 2>/dev/null | sort -n | tail -1 | cut -d' ' -f2-); "
          "[ -n \"$F\" ] || { echo 'No capture files in loot'; exit 0; }; echo \"== $F\"; tshark -r \"$F\" "
          "-q -z io,phs 2>&1 | head -80"},
         &screen::create_tool_module_screen,
         view::ICON_ACTIVITY},
        {"net-pcap-talkers",
         "PCAP top talkers",
         "tshark IPv4 conversation summary of the newest loot capture.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
          "D=\"$HOME/.local/share/threatmatrix/loot\"; "
          "F=$(find \"$D\" -type f \\( -name '*.cap' -o -name '*.pcap' -o -name '*.pcapng' \\) -printf '%T@ "
          "%p\\n' 2>/dev/null | sort -n | tail -1 | cut -d' ' -f2-); "
          "[ -n \"$F\" ] || { echo 'No capture files in loot'; exit 0; }; echo \"== $F\"; tshark -r \"$F\" "
          "-q -z conv,ip 2>&1 | head -80"},
         &screen::create_tool_module_screen,
         view::ICON_NET},
        {"net-nmap-structured",
         "nmap structured",
         "Gateway top-100 TCP service scan with XML parse, host/port lines and JSON to loot.",
         platform::Capability::Network,
         false,
         true,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
          "P=/usr/share/threatmatrix/scripts/nmap_structured.py; "
          "[ -f \"$P\" ] || P=\"$HOME/.local/share/threatmatrix/scripts/nmap_structured.py\"; "
          "U=${SUDO_USER:-$(id -un)}; H=$(getent passwd \"$U\" | cut -d: -f6); "
          "D=\"${XDG_DATA_HOME:-$H/.local/share}/threatmatrix/loot/network\"; "
          "GW=$(ip route show default 2>/dev/null | awk '{print $3; exit}'); T=${GW:-127.0.0.1}; "
          "python3 \"$P\" --target \"$T\" --ports '--top-ports 100' --service --json-out "
          "\"$D/nmap_structured.json\""},
         &screen::create_tool_module_screen,
         view::ICON_RADAR},
        {"net-pcap-dns",
         "PCAP preset: DNS",
         "Capture DNS traffic for 20s to a timestamped pcap in loot.",
         platform::Capability::Filesystem,
         false,
         true,
         {"/bin/sh",
          "-c",
          "P=/usr/share/threatmatrix/scripts/pcap_capture.sh; [ -x \"$P\" ] || "
          "P=\"$HOME/.local/share/threatmatrix/scripts/pcap_capture.sh\"; "
          "\"$P\" dns 20 port 53"},
         &screen::create_tool_module_screen,
         view::ICON_FILE_TEXT},
        {"net-pcap-http",
         "PCAP preset: HTTP",
         "Capture HTTP/8080 traffic for 20s to a timestamped pcap in loot.",
         platform::Capability::Filesystem,
         false,
         true,
         {"/bin/sh",
          "-c",
          "P=/usr/share/threatmatrix/scripts/pcap_capture.sh; [ -x \"$P\" ] || "
          "P=\"$HOME/.local/share/threatmatrix/scripts/pcap_capture.sh\"; "
          "\"$P\" http 20 tcp port 80 or tcp port 8080"},
         &screen::create_tool_module_screen,
         view::ICON_FILE_TEXT},
        {"net-pcap-dhcp",
         "PCAP preset: DHCP",
         "Capture DHCP traffic for 20s to a timestamped pcap in loot.",
         platform::Capability::Filesystem,
         false,
         true,
         {"/bin/sh",
          "-c",
          "P=/usr/share/threatmatrix/scripts/pcap_capture.sh; [ -x \"$P\" ] || "
          "P=\"$HOME/.local/share/threatmatrix/scripts/pcap_capture.sh\"; "
          "\"$P\" dhcp 20 port 67 or port 68"},
         &screen::create_tool_module_screen,
         view::ICON_FILE_TEXT},
        {"net-pcap-arp",
         "PCAP preset: ARP",
         "Capture ARP traffic for 20s to a timestamped pcap in loot.",
         platform::Capability::Filesystem,
         false,
         true,
         {"/bin/sh",
          "-c",
          "P=/usr/share/threatmatrix/scripts/pcap_capture.sh; [ -x \"$P\" ] || "
          "P=\"$HOME/.local/share/threatmatrix/scripts/pcap_capture.sh\"; "
          "\"$P\" arp 20 arp"},
         &screen::create_tool_module_screen,
         view::ICON_FILE_TEXT},
        {"net-kismet-status",
         "Kismet status",
         "Kismet version, service state and REST status.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; if command -v kismet >/dev/null 2>&1; then "
          "kismet --version 2>&1; "
          "else echo 'kismet not installed (apt install kismet)'; fi; echo; systemctl is-active kismet 2>&1; "
          "echo; curl -s --max-time 3 http://127.0.0.1:2501/system/status.json 2>&1 | head -c 600"},
         &screen::create_tool_module_screen,
         view::ICON_ACTIVITY},
        {"net-kismet-capture",
         "Kismet capture",
         "Bounded Kismet capture on the dedicated Wi-Fi radio (20s).",
         platform::Capability::Network,
         true,
         true,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
          "P=/usr/share/threatmatrix/scripts/kismet_capture.py; "
          "[ -f \"$P\" ] || P=\"$HOME/.local/share/threatmatrix/scripts/kismet_capture.py\"; python3 \"$P\" "
          "--seconds 20"},
         &screen::create_tool_module_screen,
         view::ICON_ACTIVITY},
        {"net-dns-reverse",
         "DNS reverse gateway",
         "PTR lookup of the default gateway (getent/dig/host).",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; GW=$(ip route show default 2>/dev/null | "
          "awk '{print $3; exit}'); "
          "[ -n \"$GW\" ] || { echo 'no default gateway'; exit 0; }; echo \"gateway $GW\"; getent hosts "
          "\"$GW\" 2>&1; "
          "if command -v dig >/dev/null 2>&1; then dig -x \"$GW\" +short 2>&1; elif command -v host "
          ">/dev/null 2>&1; then host \"$GW\" 2>&1; "
          "elif command -v nslookup >/dev/null 2>&1; then nslookup \"$GW\" 2>&1 | head -20; else echo 'no "
          "dig/host/nslookup installed'; fi"},
         &screen::create_tool_module_screen,
         view::ICON_GLOBE},
        {"net-dns-query",
         "DNS test query",
         "Query example.com via the gateway resolver (dig/nslookup).",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; GW=$(ip route show default 2>/dev/null | "
          "awk '{print $3; exit}'); "
          "[ -n \"$GW\" ] || { echo 'no default gateway'; exit 0; }; echo \"resolver $GW\"; "
          "if command -v dig >/dev/null 2>&1; then dig @\"$GW\" example.com +short +time=3 +tries=1 2>&1; "
          "elif command -v nslookup >/dev/null 2>&1; then nslookup example.com \"$GW\" 2>&1 | head -20; "
          "else echo 'no dig/nslookup installed'; fi"},
         &screen::create_tool_module_screen,
         view::ICON_GLOBE},
        {"net-ssdp-scan",
         "SSDP / UPnP scan",
         "M-SEARCH multicast discovery; prints LOCATION/SERVER/USN.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "P=/usr/share/threatmatrix/scripts/ssdp_scan.py; [ -f \"$P\" ] || "
          "P=\"$HOME/.local/share/threatmatrix/scripts/ssdp_scan.py\"; "
          "if command -v python3 >/dev/null 2>&1; then python3 \"$P\" --seconds 4; else echo 'python3 not "
          "installed'; fi"},
         &screen::create_tool_module_screen,
         view::ICON_RADAR},
        {"net-llmnr-monitor",
         "LLMNR / NBNS monitor",
         "Passive 10s capture of LLMNR (5355) and NetBIOS (137) traffic.",
         platform::Capability::Filesystem,
         false,
         true,
         {"/bin/sh",
          "-c",
          "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; timeout 10 tcpdump -i any -nn -l 'udp port "
          "5355 or udp port 137' 2>&1"},
         &screen::create_tool_module_screen,
         view::ICON_ACTIVITY},
        {"net-llmnr-query",
         "LLMNR query",
         "Send LLMNR multicast queries for wpad/gateway/router and print answers.",
         platform::Capability::Filesystem,
         false,
         false,
         {"/bin/sh",
          "-c",
          "P=/usr/share/threatmatrix/scripts/llmnr_query.py; [ -f \"$P\" ] || "
          "P=\"$HOME/.local/share/threatmatrix/scripts/llmnr_query.py\"; "
          "if command -v python3 >/dev/null 2>&1; then python3 \"$P\" --names wpad,gateway,router --seconds "
          "3; else echo 'python3 not installed'; fi"},
         &screen::create_tool_module_screen,
         view::ICON_RADAR},
        {"net-default-creds",
         "Default creds probe",
         "Gateway login path probe and HTTP Basic default-credential test (authorized only).",
         platform::Capability::Network,
         true,
         false,
         {"/bin/sh",
          "-c",
          "P=/usr/share/threatmatrix/scripts/default_creds.py; [ -f \"$P\" ] || "
          "P=\"$HOME/.local/share/threatmatrix/scripts/default_creds.py\"; "
          "if command -v python3 >/dev/null 2>&1; then python3 \"$P\" --attempt; else echo 'python3 not "
          "installed'; fi"},
         &screen::create_tool_module_screen,
         view::ICON_LOCK},
        {"net-lan-guard",
         "LAN guard",
         "ARP baseline with new-device and MAC-change alerts, toast, webhook and CSV loot.",
         platform::Capability::Filesystem,
         false,
         false,
         {},
         &screen::create_lan_guard_screen,
         view::ICON_SHIELD},
    };
    return rows;
}

} // namespace catalog
} // namespace model
