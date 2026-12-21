# Threat Matrix

Portable wireless security auditing for **M5Stack Cardputer Zero** — a
keyboard-driven 320×170 LVGL toolkit that reimplements the HaleHound-CYD audit
suite on the Linux radio stack (nl80211/mac80211, BlueZ) instead of ESP32.

| | |
| --- | --- |
| Display name | Threat Matrix |
| Package / binary / repo slug | `threatmatrix` |
| Version | `0.2.0` |
| Target | Cardputer Zero / Zero Lite (CM0, AArch64, 512 MB RAM, 320×170 panel, 46-key keyboard) |
| UI | LVGL 9.5, framebuffer + evdev on device, SDL on desktop |
| License | MIT — see [LICENSE](LICENSE) and [NOTICE](NOTICE) |

## What exists today (verified on FogoPuter, 2026-12-21)

- **Shell:** hierarchical keyboard-first menu with type-to-filter, live accent
  themes (8), brightness / timeout / rotation, PIN lock + idle auto-lock,
  first-run authorized-use notice, About, help popups, screenshot key and
  clean short-Esc / long-Esc navigation.
- **Wi-Fi (passive):** structured AP scanner with evil-twin detection and
  CSV/JSONL loot; dual-band monitor workspace (airodump-ng live AP/client
  list + pcap/CSV); probe-request sniffer grouped by MAC; passive 802.11
  frame monitor with subtype classifier and per-channel counters; WiFi
  Guardian deauth/disassoc alerts; wardriving with GPS fix (CSV + WiGLE CSV
  + GPX, untagged fallback); handshake tool with EAPOL M1–M4 quality check
  and hashcat `.22000` conversion when `hcxpcapngtool` is installed.
- **Wi-Fi (active, gated):** injection self-test with an interface/PHY/MAC
  bound verification marker; deauth flood, beacon spam and auth flood;
  WPS PIN attack (reaver on a monitor VIF); handshake capture + deauth kick +
  aircrack-ng; Evil Portal (hostapd + dnsmasq + captive HTTP cred capture);
  rogue AP. Every transmitting module requires verified injection and
  per-session authorized-use confirmation.
- **Bluetooth / BLE:** BlueZ D-Bus scan (12 s) with raw AD-structure decode
  for iBeacon, Eddystone (UID/URL/TLM/EID), AirTag/FindMy, Apple Continuity,
  Fast Pair, Swift Pair and Samsung; tracker flag; CSV/JSONL loot. Falls
  back to `btmgmt find` when the D-Bus helper is unavailable. Implemented and
  gated: BLE GATT enumerate/read/write/notify and the active BLE suite
  (beacon, rotating spam, replay/spoof, tracker advert) behind BlueZ
  advertising/GATT capability probes plus per-session authorization.
- **Network:** nmap host discovery + per-host port scan, structured nmap
  XML/JSON gateway scan, gateway port scan, TLS certificate inspection,
  gateway HTTP headers, traceroute, SMB share listing, SNMP walk, mDNS
  browse, SSDP/UPnP discovery, LLMNR query + LLMNR/NBNS monitor, default
  credential login probe, Kismet status/capture, PCAP capture presets (DNS,
  HTTP, DHCP, ARP), PCAP summary / protocol hierarchy / top talkers, LAN
  guard ARP baseline with new-device/MAC-change toast + webhook alerts, live
  tcpdump, interfaces/routes/ARP/DNS/listening ports/connections.
- **Signal Matrix:** live Wi-Fi RSSI from `iw link`, RSSI chart, spectrum and
  waterfall plots (synthetic RF labelled as such; accent-driven palette),
  ENTER full-screen focus mode and 2.4/5 GHz channel axis label.
- **Hardware I/O:** IR features + raw receive/decode/TV-B-Gone, serial port
  list / monitors / AT probe, I2C list/scan/read/write test, SPI list and
  transfer, GPIO detect/info/read/write test, USB list, block devices, disk
  usage, USB loot export, GPS/LoRa probes, BadUSB HID test, loot HTTP server,
  Radio Test capability matrix and staged update check/installer.
- **Workflow:** Engagement metadata/timeline and Markdown/HTML/JSON reports
  with hashed loot ZIP; loot manager (browse/preview/rename/delete);
  user-script/payload manifests with argument forms and autosaving script
  editor; scheduled payloads and webhook automation; authenticated
  off-by-default WebUI (status/logs/loot/jobs/keypad/live screen).
- **Localization:** English, Japanese and Simplified Chinese UI strings,
  system-language detection and a Settings language selector with live shell
  rebuild; bundled NotoSansCJK font loading. Module titles remain technical
  English where that is the normal security-tool term.
- **System:** security tool inventory + installer, rockyou wordlist download,
  Markdown loot report, kernel/app logs, interactive terminal with passwordless
  `sudo` support, user-script discovery (`~/.local/share/threatmatrix/scripts`).
- **Evidence handling:** 0600 files, atomic writes, `manifest.jsonl` chain of
  custody (timestamp, bytes, SHA-256), export with `SHA256SUMS`, configurable
  export destination. Stale child jobs are cleaned on startup by recorded PID
  + `/proc` start time (never blanket `pkill`), and orphaned monitor VIFs on
  the dedicated radio are restored to managed mode.
- **Honest capability gates:** monitor/AP checks probe only the dedicated
  (non-uplink) radio's PHY; injection requires the bound self-test; serial,
  GPS, NFC, CC1101 and NRF24 probes inspect real device/sysfs metadata.

## Known gaps

- CC1101 / NRF24 / NFC / RFID / LoRa / SDR protocol drivers (detection is
  metadata-only; no transceiver code yet). AirTag "scream" is not
  implemented; tracker detection/replay advert is.
- Hardware-specific paths (active BLE GATT/advertising, Kismet, GPS/LoRa/IR,
  I2C/SPI/GPIO write, BadUSB, WebUI) remain capability-gated and show honest
  unavailable states when the radio, module or tool is absent; see
  `docs/DEVICE-NOTES.md` for what was actually exercised on FogoPuter.
- Application Store submission is staged (`share_code` `TRMX`, four clean
  320×170 device screenshots); merge/review of the store PR is controlled by
  the Application Store maintainers.

## Build

Desktop (SDL) preview and host tests:

```sh
cmake --preset linux-x86-64
cmake --build --preset linux-x86-64-dbg
ctest --preset linux-x86-64-dbg --output-on-failure
./build/linux-x86-64/Debug/threatmatrix
```

Device cross build + Debian package (AArch64):

```sh
cmake --workflow --preset cp0-cross-package
# artifact: dist/threatmatrix_0.2.0_rev1_arm64.deb
```

Full detail, including the host prerequisites and the BSP sysroot, is in
[docs/guides/BUILD.md](docs/guides/BUILD.md).

## Install on a device

```sh
scp dist/threatmatrix_0.2.0_rev1_arm64.deb <user>@<device>:~
ssh <user>@<device> 'sudo apt install ./threatmatrix_0.2.0_rev1_arm64.deb'
ssh <user>@<device> 'systemctl --user restart APPLaunch.service'
```

APPLaunch ships as a **user** unit on this image; `sudo systemctl restart
APPLaunch.service` fails with "Unit not found". Use `systemctl --user`.

Installed layout:

| Path | Purpose |
| --- | --- |
| `/usr/bin/threatmatrix` | Application executable |
| `/etc/threatmatrix.conf` | System-default settings |
| `/usr/share/threatmatrix/` | Runtime assets: fonts, images, audio, scripts |
| `/usr/share/APPLaunch/applications/threatmatrix.desktop` | APPLaunch launcher entry |
| `/usr/share/APPLaunch/share/images/threatmatrix*.png` | Launcher icons |
| `/usr/share/doc/threatmatrix/` | README and third-party asset licence notes |

See [docs/guides/PACKAGE-AND-INSTALL.md](docs/guides/PACKAGE-AND-INSTALL.md).

## Documentation

| Doc | Contents |
| --- | --- |
| [docs/ROADMAP.md](docs/ROADMAP.md) | Every module, tiered, with hardware gates, dependencies, effort and acceptance criteria |
| [docs/PLAN-2026-12-21.md](docs/PLAN-2026-12-21.md) | Current prioritized build plan and audit log |
| [docs/DEVICE-NOTES.md](docs/DEVICE-NOTES.md) | Device truth (M0) and dated on-device verification evidence |
| [docs/ETHICS.md](docs/ETHICS.md) | Authorized-use policy and gating rules for active modules |
| [docs/guides/BUILD.md](docs/guides/BUILD.md) | Host and cross builds, presets, toolchain notes |
| [docs/guides/PACKAGE-AND-INSTALL.md](docs/guides/PACKAGE-AND-INSTALL.md) | `.deb`, APPLaunch registration, device install |
| [docs/guides/SHELL-CONTRACT.md](docs/guides/SHELL-CONTRACT.md) | Screen/widget/module contract and capability honesty rules |
| [docs/guides/DEVICE-VERIFICATION.md](docs/guides/DEVICE-VERIFICATION.md) | Runbook for the blocking hardware-capability checks |
| [docs/guides/ADDING-A-MODULE.md](docs/guides/ADDING-A-MODULE.md) | Module contract: model/view/screen, gating, honest states |
| [docs/guides/INPUT-AND-NAVIGATION.md](docs/guides/INPUT-AND-NAVIGATION.md) | Keyboard matrix, evdev codes, navigation and Esc rules |
| [docs/guides/HARDWARE-GATING.md](docs/guides/HARDWARE-GATING.md) | Capability detection and the "module required" state |
| [docs/guides/TROUBLESHOOTING.md](docs/guides/TROUBLESHOOTING.md) | Framebuffer, input, launcher, packaging failures |
| [CONTRIBUTING.md](CONTRIBUTING.md) | Contributor workflow, checks, and module/catalog conventions |
| [PUBLISH.md](PUBLISH.md) | Application Store record and submission status |

## Attribution

Threat Matrix is a Cardputer Zero port of **HaleHound-CYD** © 2026 Jesse C.
Hale, which derives from **ESP32-DIV** © 2023 CiferTech; both MIT. The
application scaffold comes from the CardputerZero Template © 2026 M5Stack
Technology CO LTD. No upstream source has been copied — see [NOTICE](NOTICE).

## Authorized use

Audit only networks and systems you own or are authorized to test. Active
modules are gated behind detected hardware capability and an explicit
confirmation. See [docs/ETHICS.md](docs/ETHICS.md).
