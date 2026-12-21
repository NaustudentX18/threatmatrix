# Threat Matrix — capability gap analysis vs. the Cardputer Zero security ecosystem

Date: 2026-12-15. Scope: research + gap register, no implementation. Sources: Threat
Matrix codebase and docs; reference apps on disk (`~/Work/projects/bruce-cpz`,
`~/Work/projects/bruce-src`, `~/Work/projects/raspyjack-src`); live FogoPuter probe;
CardputerZero App Store / collection listings; Kali Cyberdeck for CardputerZero docs.

## 1. Executive summary

Threat Matrix today is a **good shell + 4 catalog entries + an M2 demo visualisation**,
not a working pentest toolkit. Reference apps on the same hardware (`RaspyJack`,
`BruceCardputerZero`) ship hundreds of usable flows and native structured modules.

| Thing | Threat Matrix | RaspyJack (CPZ) | Bruce CPZ | Bruce ESP32 |
| --- | --- | --- | --- | --- |
| Working offensive/recon flows | 3 tools (`iw dev`, `iw scan`, `bluetoothctl --version`) | 231 payloads / 16 categories | ~20 categories, ~120 rows + native BLE/portal/wardrive/RF/RFID/GPS | full ESP32 suite (Wi-Fi/BLE/RF/NRF24/IR/RFID/ether/BadUSB) |
| Structured module screens | Signal Matrix only | LCD-style UI + WebUI + Payload IDE | Wi-Fi scan, BLE scan, RF, RFID, GPS, guided Nmap | rich native menus |
| Loot / export / reports | none | loot browser, WiGLE, handshakes, CSV/JSON, WebUI | creds CSV, WiGLE CSV, .sub, .nfc, captures | SD files, .sub, .nfc, PCAP-ish |
| Privilege model | terminal only (`sh -c` sudo) | whole app runs root (`sudo` wrapper) | sudoers scoped to binary + `--root-sh` | n/a |
| Remote / WebUI | none | WebUI dashboard + virtual input + IDE | WebUI file server | WebUI |
| Hardware suites | none (all probes placeholders) | CC1101/NFC/GPS/I2C/IR/USB/SDR/LoRa | CC1101/NFC/RFID/GPS/I2C/SPI/UART/GPIO/IR/USB/SDR | CC1101/NRF24/PN532/ST25R/NRF24/IR/GPS/FM |

**Bottom line:** to be a daily professional tool, the app needs (a) privilege and
interface lifecycle plumbing, (b) real structured passive Wi-Fi/BLE/network modules
with loot/export, (c) active Wi-Fi/BLE modules after injection verification, (d)
the M5 cap/hardware suites (CC1101, NFC/RFID, LoRa/GPS, IR, serial/GPIO), and (e)
pro workflow features (engagement/loot, reporting, remote WebUI, payloads/automation,
device lock/stealth). Section 4 registers all items; Section 6 gives the build order.

## 2. Live device truth (FogoPuter, probed 2026-12-15)

- Hardware: RP3A0 CM0 (quad A53 1 GHz, 446 MB usable RAM), 320×170 panel, 46-key
  keyboard, no touch. Onboard BCM43439 `wlan0` (2.4 GHz, monitor-capable); USB ALFA
  RTL8821AU/8812AU `wlan1` (monitor-capable per `iw phy`, currently DOWN; injection
  still unverified). Bluetooth hci0 Murata CYW4343A2 (BlueZ 5.82, currently DOWN).
  IR TX/RX overlays loaded (`/dev/lirc0` TX, `/dev/lirc1` RX). `eth0` = USB 10/100
  LAN (down). SPI `spidev0.1`, I2C buses, UART `/dev/ttyS0` (serial0), GPIO chips,
  IR, battery gauge `bq27220`, camera IMX219, audio. M5 cap apps are installed
  (CC1101+NFC, CC1101 SubG chat, LoRa-1262+GPS); current i2c scan shows no obvious
  NFC chip at 0x50, so attached caps must be probed rather than assumed.
- Sudo: user `fogo` has full passwordless sudo on this image (not guaranteed on every
  store image; RaspyJack's own docs warn about images where it is missing).
- Installed security tooling (selected; PATH includes `/usr/sbin`):
  `iw`, `iwconfig`, `rfkill`, `aircrack-ng` suite (`airmon-ng`, `airodump-ng`,
  `aireplay-ng`, `airolib-ng`), `wifite`, `kismet`/`kismet_server` (+many capture
  drivers), `nmap`, `arp-scan`, `tcpdump`, `tshark`, `editcap`/`capinfos`/`mergecap`,
  `scapy`, `hostapd`, `dnsmasq`, `bluez` (`bluetoothctl`, `btmgmt`, `hciconfig`,
  `hcitool`, `gatttool`, `l2ping`), `gpsd`, `flashrom`, `i2c-tools`, `gpiod`,
  `ir-ctl`, `openssl`, `nc`, `curl`, `wget`, `nft`/`iptables`.
- **Not installed / must be added for parity:** `mdk4`, `hcxdumptool` /
  `hcxpcapngtool`, `bettercap`, `responder`, `smbclient`, `gpsd-clients` (gpsmon
  absent), `hashcat` (CM0 CPU makes WPA cracking impractical anyway — export for PC),
  `rtl-433`/`rtl-sdr` if a dongle is ever attached.
- Installed reference apps on device: `bruce_cardputerzero`, `raspyjack` (runs as root
  through its wrapper), M5 cap apps (`Cap-CC1101-NFC`, `Cap-CC1101-SubG-Chat`,
  `Cap-LoRa-1262`, `Cap-LoRa-1262-GPS`).

## 3. What Threat Matrix actually has today

Done and device-verified: shell/navigation/filter, titlebar status bar, screenshot,
settings basics, terminal (with sudo), ProcessRunner, data-driven catalog (4 rows),
user scripts dir, capability framework (several honest "unverified" gates), M2 DSP +
signals widgets + Signal Matrix (live `iw link` RSSI, synthetic RF spectrum/waterfall),
70 host tests. Everything is uncommitted (see HANDOVER).

Missing at a structural level:

- No module-level privilege/root execution (most recon/attack tools need root/raw).
- No real interface lifecycle (monitor/AP/managed, channel, MAC, cleanup on crash).
- No loot/session/engagement storage, browser, export, or reporting.
- No structured result parsers/screens beyond RSSI (raw log only).
- No WebUI/remote control/export, no USB gadget/BadUSB, no package/tool installer.
- No real hardware probes for CC1101/NFC/RFID/LoRa/GPS/NRF24/USB dongles.
- No forms/dialogs for parameters (SSID, channel, target BSSID, port, BPF filter, URL,
  wordlist, args), no tables/detail views with sorting/filtering, no job manager.
- No PIN/device lock, stealth mode, i18n, OTA/update, diagnostics/self-test.

## 4. Gap register (everything still needed)

Priorities: **P0** = required for safe daily work; **P1** = passive recon/analysis
(daily high value, no injection); **P2** = active/transmit (injection/authorization
gated); **P3** = M5 cap & hardware suites; **P4** = pro workflow/automation/polish.
Mapping to `docs/ROADMAP.md` modules is in parentheses.

### P0 — Foundations (must land before any real field use)

| # | Item | Detail / acceptance |
| --- | --- | --- |
| P0.1 | **Privileged execution model** | Module descriptors declare `needs_root`; ProcessRunner can launch via scoped helper (`sudo -n`, single-binary sudoers rule like Bruce `--root-sh`, or password prompt fallback) with argv-only execution (no user data in shell). UI shows root/unauth state. Never ship blanket sudo requirement silently. |
| P0.2 | **Interface lifecycle manager** | Choose attack radio (`wlan1` default; never disturb uplink `wlan0` unless operator explicitly picks it). Start/stop managed/monitor/AP modes (airmon-ng + manual `iw` fallback), channel, txpower, power-save off, MAC randomization; guaranteed restore on stop/crash/SIGINT; rfkill handling; persist last mode in settings. |
| P0.3 | **Real capability probes + Radio Test** | `Radio Test` module: monitor-VIF create/delete test on each radio; explicit injection self-test (lab-only, creates canary frame); BlueZ adapter power/scan/adv/GATT tests; CC1101/NFC probe via SPI/I2C chip IDs; LoRa/GNSS probe via UART/gpsd; `/dev/lirc*`, serial, GPIO, USB dongles, storage. Distinct states: available / detected-not-verified / missing + detail. |
| P0.4 | **ProcessRunner v2 / job manager** | PTY support (line-buffered tools + interactive prompts), root launch, direct-to-file stdout for captures, exit code, timeouts, process-group kill, output rate cap/ring buffer, background jobs across screens with active-job indicator and stop/restart, graceful cleanup on SIGINT/quit. |
| P0.5 | **Loot + engagement model** | `~/.local/share/threatmatrix/engagements/<name>/...` (or USB): metadata (operator, scope, authorization note, interface, start/end), streaming JSONL/CSV/PCAP/GPX outputs, 0600 perms, disk-space guard, atomic writes; loot root setting (eMMC/USB). |
| P0.6 | **Loot browser/export** | File list with size/type/date; preview text/CSV/JSON, pcap summary (`capinfos`/`tshark`); rename/delete; export via WebUI/HTTP/SCP/USB mass storage; chain-of-custody manifest (sha256). Never load a capture into RAM. |
| P0.7 | **Structured UI kit** | Reusable forms/dialogs (text, number, choice/picker, toggle, confirm), table/list with columns + detail view + sort/filter, progress + status chips, help popup per module, log viewer with follow/filter/export, modal authorization prompt, field validation. Keyboard-only at 320×170. |
| P0.8 | **Tool/package manager** | Detect missing binaries with Debian package names, install via `apt` with consent/progress, version display, dependency hints; built-in help/usage per tool; works on stock Trixie (RaspyJack shows ~59 deps available in stock). |
| P0.9 | **Device lock, stealth, safety** | PIN/password lock + idle lock; per-engagement authorized-use confirmation recorded; stealth mode (random MAC/hostname, drop inbound on untrusted LAN); panic stop-all (kills AP/DNS/iptables/child jobs); secrets redaction; secure captured-credential file permissions; clear destructive-action warnings. |
| P0.10 | **Remote/WebUI access** | HTTP/WebSocket dashboard: live status/screen, virtual keyboard, module/launcher, live logs, loot browse/download, optional Web KVM (JPEG/WS like RaspyJack). Off by default; PIN auth; bind control (USB/LAN/off). Also document SSH/SCP. |
| P0.11 | **Diagnostics + self-test** | Hardware health screen (battery/thermal/power draw, radios, storage, tools), app log viewer, config backup/restore, crash cleanup verification, update/version check, About/licenses/regulatory, i18n EN/JA/ZH (CJK font). |

### P1 — Passive Wi-Fi / BLE / network recon (daily core; M3 + beyond)

| # | Item | Detail / acceptance |
| --- | --- | --- |
| P1.1 | **Wi-Fi AP scanner (structured)** | Parse `iw scan` into table: SSID, BSSID, band/channel/freq, RSSI dBm, security (WPA/WPA2/WPA3/OWE/Enterprise), ciphers/AKM, WPS, vendor IE, country, hidden; sort/filter/detail; signal history chart; save CSV/JSONL (WiFi Scanner). |
| P1.2 | **Monitor-mode capture workspace** | wlan1 monitor on with verified VIF + channel hop; live packet monitor (per-channel frame counters/rates, mgmt/ctrl/data and subtype breakdown, channel occupancy); channel analyzer; packet count/rate stats (Packet Monitor). |
| P1.3 | **Probe sniffer** | Capture probe requests/responses: source MAC, requested SSID(s) / PNL, RSSI, count, time; group by device; save (Probe Sniffer). |
| P1.4 | **Station scanner** | Map clients to APs from 802.11 headers, list associated/unassociated stations, RSSI, OUI vendor, probe/assoc history; select to target (Station Scanner). |
| P1.5 | **Handshake / PMKID capture** | Capture EAPOL/PMKID to pcap (`airodump-ng` or `hcxdumptool` once installed), quality check (EAPOL/M1-M4 count), convert/sanitize to hashcat `.22000` (`hcxpcapngtool`; or pure parser if added), save to loot with metadata; no cracking claim on CM0 — export for PC/hashcat (SIGINT EAPOL Capture, WiGLE). |
| P1.6 | **Wardriving (Wi-Fi + BLE)** | GPS-optional: log APs/clients/BLE devices to WiGLE CSV + GPX, stats counters, alerts on watchlist MACs; works untagged without GPS; upload/export (SIGINT Wardriving). |
| P1.7 | **Passive RF threat/detection suite** | WiFi Guardian: deauth/disassoc flood, beacon anomalies, rogue AP/evil twin, Karma/probe-response patterns, auth/assoc flood; jam detect: SubGHz Sentinel (CC1101), 2.4 GHz Watchdog (NRF24) when caps present; Full Spectrum aggregation. |
| P1.8 | **PCAP capture + analysis** | tcpdump on monitor/eth0/usb0/wlan managed with BPF presets (handshake, deauth, DNS, DHCP, ARP, TLS SNI, host), live summary, stop/save; tshark/capinfos summaries, top talkers, protocol hierarchy, follow/stream extract, export pcap to PC/WebUI. |
| P1.9 | **BLE scanner + parser** | Adapter bring-up; structured device list (addr/type/name/RSSI/vendor, connectable, service UUIDs, manufacturer data, last seen), sort/filter/detail, live RSSI chart; classic BT discovery. Advertisement decoding: iBeacon/Eddystone/Apple Continuity/AirTag-FindMy/FastPair/SwiftPair/Samsung/Tile. Tracker + Flock/camera detection, glasses counter (BLE Scanner, Lunatic Fringe Tracker/AirTag Detect, Flockjaw, Drone Detect). |
| P1.10 | **GATT recon** | Connect/enumerate services/characteristics/descriptors, read/write/notify, pairing/bond state, Device Information; honest unavailable without verified GATT (BLE Scanner GATT, WhisperPair/Airoha RACE/SkeletonKey/KARR preliminary). |
| P1.11 | **Host discovery + inventory** | Gateway/subnet/interface detection; ARP scan + nmap host discovery parsed into table: IP, MAC, vendor, hostname, gateway/self tag, last seen; history; save; export (guided Nmap like Bruce, network mapper). |
| P1.12 | **Guided Nmap port/service scans** | Target picker; presets (top-100 connect, full ports, service/version `-sV`, safe NSE, UDP, OS with root), live progress, parse into host/port/service table; save XML/JSON; background job (nmap fast/full). |
| P1.13 | **Service/network recon tools** | Banner grab (nc/openssl), TLS cert/chain inspector, HTTP headers/robots/security headers, DNS tools (dig/NS/MX/PTR, zone-transfer check, whois, subdomain/wordlist), traceroute, MAC/vendor lookup, mDNS/SSDP/LLDP/CDP discovery; SMB share listing (needs smbclient install); SNMP walk; default-credential scanner (HTTP/FTP/SSH/Telnet) (recon payloads parity). |
| P1.14 | **Kismet integration** | Start/stop Kismet with correct source; consume JSON/REST into structured AP/client/BLE tables or use its WebUI; pcapng capture; saves from kismet. |
| P1.15 | **Local network / interface dashboard** | Interfaces/IP/routes/DNS, public IP, Wi-Fi link detail, ping/traceroute/DNS lookup quick actions, traffic per interface, connected clients via ARP; network health. |

### P2 — Active Wi-Fi / BLE (only after injection verified + per-session authorization; M4)

| # | Item | Detail / acceptance |
| --- | --- | --- |
| P2.0 | **Injection verification gate** | Prove raw TX on wlan1 (monitor+aireplay/mdk4 test frame, controlled lab), record result; only then flip `wifi_inject` capability true. Keep active modules hidden/unavailable until then. |
| P2.1 | **Deauth / disassoc** | Targeted BSSID+client or broadcast, reason code, count/rate, start/stop; visible "active" banner + confirmation (WiFi Deauther). |
| P2.2 | **Beacon spam / SSID pool** | Configurable SSID list/random pool, channels/rates; mdk4 or native; stop cleanly (Beacon Spammer, SSID pool). |
| P2.3 | **Auth / assoc / probe flood** | Rate-controlled auth-frame/assoc/probe flooding with stop path (Auth Flood, Phantom Flood). |
| P2.4 | **Evil twin / captive portal / rogue AP** | hostapd+dnsmasq AP with cloned SSID/channel; portal templates (local library/84 templates from RaspyJack pattern), credential capture to loot, verify-password variant, custom HTML, clone-AP scan→pick→clone; clean teardown + restore uplink (Captive Portal, Karma AP, Evil Twin). |
| P2.5 | **Karma / probe-response / PMKID auto** | Rogue AP answering probes with requested SSIDs; automated handshake/PMKID capture via hcxdumptool/wifite-style orchestration; CIW zero-click and WPS pixie flow (gated/verified hardware) (SIGINT Karma, EAPOL auto). |
| P2.6 | **BLE active suite** | BLE spam families (Apple pairing/action, Android Fast Pair, Samsung, Windows Swift Pair, All rotate — Bruce has native reference); BLE beacon flood; spoofer/replay advertisement; BLE HID/BadUSB-Ducky over BLE; tracker replay/flood/AirTag scream; BLE DoS/MITM/audio inject only with explicit authorized gate (BLE Beacon, BLE Spoofer, Lunatic Fringe active, WhisperPair, etc.). |
| P2.7 | **Active L2/L3 network suite** | ARP scan/poison/MITM, DNS hijack/spoof, rogue gateway, DHCP rogue/starve/snoop, IPv6 RA, LLMNR/NBT-NS/mDNS/SSDP/CDP/LLDP spoof & Responder, WPAD/proxy ARP, ICMP redirect, VLAN hopping/trunk, STP root, MAC flood, SYN flood; each with confirmation, rate limits, stop + cleanup (firewall teardown), loot/exfil hooks. |
| P2.8 | **Credential & auth tooling** | HTTP/FTP/Telnet/SSH credential capture/brute (authorized), default creds lists, NTLM relay/crack (impacket/hashcat parity; PC offload), pass-the-hash, Kerberoast, WPA handshake export/cracking (WPA cracker/aircrack-ng for small dictionaries). |
| P2.9 | **Tunnels / remote access / exfil** | Reverse-shell generator (msfvenom-style presets), netcat/socat listeners, SSH client/port forwarding/pivot, Tailscale control, HTTP/DNS/ICMP/SMB/FTP/USB exfil helpers, Discord/webhook notification, dead-drop Wi-Fi file server, payload download over HTTP (remote_access + exfiltration parity). |

### P3 — Hardware suites (M5 caps, onboard I/O, external modules; M5/Tier B)

| # | Item | Detail / acceptance |
| --- | --- | --- |
| P3.1 | **M5 Cap CC1101 + NFC (SPI/I2C)** | Real detection (chip IDs, GPIO/CS mapping) and drivers; Sub-GHz: spectrum/RSSI sweep + **real waterfall feed for M2** (replace synthetic label when source is real), OOK/ASK protocol scan/decode (Princeton/CAME/Nice/etc.), record raw `.sub`, replay/send, saved profiles/replay list, frequency presets (315/433.92/868/915), brute-force, CC1101 chat/spectrum, optional jammer with strict gate (Sub-GHz suite, CC1101 SubG Chat). |
| P3.2 | **NFC / RFID** | Reuse/align with `CardputerZero/RFID` feature matrix: scan/read/dump/write/clone/emulate/sniff/crack across ST25R3916 / PN532 / MFRC522 / Chameleon / Proxmark if present; MIFARE Classic sectors/keys (dictionary, mfkey32, brute), Ultralight/NTAG/NDEF, DESFire/EMV, hotel/magic cards, Amiibo, Flipper `.nfc`/`.sub` import/export, saved card browser (RFID/NFC Epic 5). |
| P3.3 | **LoRa/GNSS Cap + USB GPS** | GPS detect/config (port/baud auto), live fix (lat/lon/alt/sats/HDOP/speed), skyplot, tracker/GPX waypoints, wardriving tagging; LoRa Meshtastic/MeshCore capture + Evil-LORA-Tunnel pattern; gpsd integration (GNSS cap). |
| P3.4 | **IR suite** | Use `/dev/lirc0` TX, `/dev/lirc1` RX and `ir-ctl`: receive/record/decode (NEC, RC5/6, SAMSUNG, SIRC…), save/replay captures, custom send, TV-B-Gone-style code DB; test now because hardware path is already live (IR Epic 5). |
| P3.5 | **Serial / UART** | `ttyS0`/USB serial detect, baud picker (1200–921600), monitor ASCII/hex, logging to loot, send data, clear; Serial Monitor (Epic 6) and device console work. |
| P3.6 | **I2C / SPI / GPIO / 1-Wire** | Bus scan (`i2cdetect -l/-y`), register dump/read/write, EEPROM dump, SPI list + flashrom read/probe, GPIO chip info/line read/set/monitor, 1-Wire enumerate/read; safety warnings; hardware recon. |
| P3.7 | **USB-C OTG / BadUSB / mass storage / stealth** | USB role switch flow: BadUSB DuckyScript runner (HID `/dev/hidg0`, payload library/editor), USB Ethernet `usb0` (10.55.0.1), MTP, FAT32 loot image, ISO mount, USB host storage mount + export; stealth mode toggles (reference Kali Cyberdeck docs). |
| P3.8 | **SDR / NRF24 / extra radios** | RTL-SDR detect + rtl_test/rtl_433/rtl_power/FM/ADS-B/APRS/POCSAG/TPMS presets where dongle present; NRF24 detect + scanner/spectrum/NRF sniffer/MouseJack if hardware attached; honest "NO MODULE DETECTED" otherwise (Jam Detect sub-GHz/2.4, Drone RID). |

### P4 — Pro workflow, automation, polish (M8 + daily use)

| # | Item | Detail |
| --- | --- | --- |
| P4.1 | **Engagement/reporting** | Named engagement scope + notes + authorization record; auto-tagged loot; timeline/event log; findings with severity/notes; export Markdown/HTML/JSON report + loot zip; hash manifest; screenshots attached; share link via WebUI. |
| P4.2 | **WebUI full console** | RaspyJack-class WebUI: live screen mirror/Web KVM, virtual keypad, launch modules/jobs, live tables (APs/clients/BLE/hosts), loot browser/edit/download, payload editor/IDE, logs; PIN auth + bind control; USB/LAN/off. |
| P4.3 | **Payload/plugin system** | Script metadata/manifests (name/category/caps/args/root), argument forms, hot reload, built-in payload library, import/export bundles, WebUI editor, Python runtime dependency checks; compatibility subset of RaspyJack-style payloads; user scripts already started. |
| P4.4 | **Automation & alerts** | Workflow chains (scan→select→capture), scheduled jobs (cron/timer), triggers/rules (new AP/client/handshake/deauth/tracker/watchlist MAC), notifications (toast, sound, webhook/Discord, meshtastic?), autonomous handshake hunter (pwnagotchi-style), event dashboard/hackstats. |
| P4.5 | **Packaging/update/release** | Store screenshots (4×320×170), app-builder copy refresh (wall of "no modules yet"), share code, release/checksums, CI cross build + tests, signed update check, tool dependency manifest, licenses (keep MIT; do not copy AGPL Bruce code into MIT — reimplement or invoke its binary), docs/help/tldr. |
| P4.6 | **Quality/ops** | Parser/state-machine unit tests for every module; crash cleanup tests; per-screen RSS/CPU benchmarks; device regression runbook; fail-safe if a module crashes (restore monitor/hostapd/dnsmasq/iptables); battery/thermal guard; long soak. |

## 5. Specific defects/limitations in current code to fix as part of P0/P1

- Capability probes: `WifiInject`, `BleScan/Adv/Gatt`, `Nrf24`, `Cc1101`, `Nfc`, `Gps`,
  `Serial` are deliberately/unimplementedly unavailable — no real hardware path
  exists yet; `WifiMonitor` only parses `iw list` (does not test creating monitor VIF).
- Catalog has 3 command tools + Signal Matrix; `wifi-scan` runs `iw dev wlan0 scan`
  without root (fails Operation not permitted) and hardcodes `wlan0` instead of an
  operator-chosen/attack radio.
- No parameters/forms: tools with variable args (target, channel, SSID, filter) cannot
  be expressed in `ModuleDescriptor` beyond fixed argv.
- Terminal uses `sh -c` (fine for interactive operator, not for catalog data safety —
  keep module argv-only).
- `SyntheticFeed` is the only spectrum source; no real RF feed yet (CC1101/SDR/monitor
  activity).
- `ModuleScreen` lacks `needs_root` / background-job / cleanup hooks; hidden active
  confirmation only exists for `active` modules and nothing exercises it yet.
- No loot directory usage beyond capability probe; scripts dir uses data root.

## 6. Recommended build order

1. **P0 Foundations (sprint 1–2):** root helper + interface manager + job manager;
   structured UI forms/tables; loot/engagement + loot browser; real probes + Radio
   Test; tool installer; PIN/lock/stealth. Without these every later module leaks
   root assumptions, does blocking shell strings, or throws data into /tmp.
2. **P1 Passive daily pack (sprint 3–5):** Wi-Fi AP scanner, monitor workspace,
   probe/station sniffer, packet monitor, handshake/PMKID capture + sanitizer,
   wardriving; BLE scanner/adv parser/tracker/Flock; host discovery + guided nmap +
   service recon; pcap capture/analysis; Kismet; WebUI dashboard. This makes it
   genuinely usable at work for passive recon and evidence collection.
3. **P2 Active pack (after injection proof):** deauth/beacon/auth flood, evil
   twin/captive portal/karma, BLE spam/beacon/spoof/HID, active L2 suite, credential
   and tunnel tools — each with confirmation, rate limits, cleanup, and stop paths.
4. **P3 Hardware pack:** CC1101 Sub-GHz + real spectrum/waterfall, NFC/RFID suite,
   GPS/LoRa, IR, serial/GPIO/I2C/SPI, USB-C OTG/BadUSB/stealth, SDR/NRF24.
5. **P4 Pro pack:** reporting/engagement, full WebUI/IDE, automation/alerts,
   release/store polish.

## 7. Risks and constraints to design around

- **Hardware limits:** CM0 A53 1 GHz, 446 MB RAM; no raw BLE sniffing on CYW4343A2
  (BlueZ scan/adv/GATT only); injection unverified on wlan1; caps only when attached.
  Every module must degrade honestly, never fake.
- **Licenses:** Threat Matrix is MIT. RaspyJack is MIT (patterns/payload ideas usable);
  Bruce CPZ is AGPL-3.0 (do not copy code into TM — use it as feature/UX reference or
  invoke binaries). Keep HaleHound/CiferTech/M5 attribution.
- **Privilege/security of the tool itself:** avoid blanket sudoers if possible; scope
  to a helper; WebUI/AP portals must be auth-protected, bind-controlled, off by
  default; captured credentials 0600; never interpolate user input into shell.
- **Legal/ethics:** active modules require explicit authorized-use confirmation per
  session/engagement; store review may reject active features (see PUBLISH.md).
- **Battery/memory:** long-running captures/scanning need streaming writes, capped
  buffers, job cleanup and battery/thermal monitoring; avoid resident DBs.

## 8. Reference quick index

- RaspyJack payloads: `~/Work/projects/raspyjack-src/payloads/<category>/`
  (wifi 21, bluetooth 9, network 35, reconnaissance 54, credentials 12, nfc_rfid 33,
  sdr 17, hardware 14, usb 6, exfiltration 12, remote_access 9, evasion 6,
  utilities 78); device copy at `/usr/share/APPLaunch/apps/raspyjack`.
- Bruce CPZ: `~/Work/projects/bruce-cpz/src/model/tool_catalog.cpp` (catalog),
  `src/platform/{ble_spam,evil_portal,wardrive,gps_*}.cpp`, screens
  `wifi_scan_screen`, `ble_scan_screen`, `rf_screen`, `rfid_screen`, `gps_app_screen`,
  `root_sh`; device binary `/usr/share/APPLaunch/bin/bruce_cardputerzero`.
- Bruce ESP32 feature list: `~/Work/projects/bruce-src/README.md` + `src/modules/`.
- Kali Cyberdeck docs: https://on-my-machine-works.github.io/kali-on-cardputerzero/
  (Web KVM, USB-C OTG/BadUSB, stealth, OTA, packaging).
- CardputerZero/RFID feature matrix; CardputerZero/CardputerZeroCollection app list.
- Threat Matrix roadmap: `docs/ROADMAP.md` (HaleHound module parity), `docs/PLAN.md`.

## 9. Delivered in the 2026-12-15 gap sweep (device-verified)

Shipped build: `/usr/bin/threatmatrix` sha256 `9e964201847eb020d4cd4e11ad4c2d893ab2bb01e42bdae910a2ff8ea21ffe05`
(host 84/84 tests, cross-built Release, installed on FogoPuter; evidence in
`docs/evidence/2026-12-15/`, details in `docs/DEVICE-NOTES.md`).

- **P0 foundations:** `ProcessRunner` root execution (`sudo -n --`, argv-only) +
  `needs_root` descriptors; `platform::network` (wireless/uplink detection, network
  CIDR, monitor VIF discovery, interface-name validation); `platform::loot`
  (private 0600 capture store + timestamped prefixes); Loot browser screen with
  capped preview; structured list/detail screens; system tool-check + apt installer
  catalog rows.
- **P1 Wi-Fi:** `WifiScanScreen` (`iw` scan parse → SSID/BSSID/channel/freq/RSSI/
  security/WPS, detail, CSV/JSONL loot); `WifiMonitorScreen` (airmon-ng monitor on
  dedicated radio, airodump-ng live CSV parse into AP+client list, pcap+CSV capture
  in loot, clean teardown restoring managed).
- **P1 BLE:** `BleScanScreen` (rfkill/hciconfig/btmgmt power+LE, 8 s find, parse
  address/type/RSSI/name, CSV/JSONL loot).
- **P1 Network:** HostScanScreen (nmap subnet discovery → host table with MAC/vendor,
  Enter runs fast port scan streaming to log + loot); catalog tools for interfaces,
  routes, ARP table, arp-scan, ping gateway, public IP, HTTP headers, DNS config,
  listening ports/connections, live tcpdump; system/security tool inventory + apt
  installer; HTTP loot server.
- **P3 partial hardware:** IR devices/features + raw receive, serial port list +
  ttyS0 monitors (9600/115200), I2C list/scan, SPI list, GPIO detect/info, USB list,
  disk usage, GPS status, root/elevated catalog tool execution.
- **Infrastructure fixes:** iw parser handles `BSS Load:` and real `SSID:` spacing;
  airodump parser handles the trailing Key column; network address mask fixed for
  nmap CIDR; status labels no longer wrap over content; titles shortened for 142 px.

**Still open from this gap register (next passes):** active Wi-Fi/BLE attacks
(deauth, beacon/auth flood, Evil Portal credential capture, Karma, BLE spam/spoof/
HID), injection verification gate + WifiInject flip, probe sniffer / per-channel
packet monitor / WiFi Guardian / jam detect, probe/assoc preference parsing, BLE
GATT enum + advert service decode, EAPOL quality + hcxpcapngtool conversion, wardriving
+ GPS integration, CC1101/NFC/RFID/LoRa cap drivers, SDR/NRF24, BadUSB/USB gadget,
WebUI/Web KVM, PIN lock/stealth, i18n, reports/automation, store screenshots.
