# Threat Matrix roadmap

Every module the port targets, in dependency order, with the hardware it needs,
what "done" means, and what is currently blocking it. This is the authoritative
scope list; `docs/PLAN.md` holds the original design rationale. Execution sequence
and acceptance criteria live in `docs/BUILD-PLAN.md` (staged 2026-12-15).

> **Expanded daily-driver scope (2026-12-15):** `docs/GAP-ANALYSIS.md` catalogs
> everything missing versus RaspyJack, Bruce CPZ, Bruce ESP32, Kali Cyberdeck and
> the device's installed tooling, prioritized P0–P4 with a recommended build order.
>
> **Progress 2026-12-21:** `docs/PLAN-2026-12-21.md` Phase 0 complete and Phase 1
> largely landed: per-radio PHY probing, interface/PHY/MAC-bound injection marker,
> real Serial/GPS/NFC/CC1101/NRF24 metadata probes, PID+starttime job cleanup and
> startup radio recovery, token-based 802.11 subtype classifier, loot SHA-256
> manifest + export checksums, BLE D-Bus scan with advert decode/tracker flag,
> WiGLE/GPX wardrive export, EAPOL quality + `.22000`, PCAP analysis tools,
> evil-twin detection, idle auto-lock, atomic 0600 settings, Radio Test and
> additional network recon tools. See DEVICE-NOTES.md for device evidence.

## How to read this

**Status**

| Value | Meaning |
| --- | --- |
| `todo` | Not started |
| `blocked` | Cannot start until a named prerequisite lands (usually device verification) |
| `wip` | In progress |
| `done` | Implemented and verified on hardware |
| `deferred` | Intentionally pushed out of the current milestone |

**Effort** — solo, including on-device verification: `S` ≤ 1 day, `M` 2–4 days,
`L` 1–2 weeks.

**Gate** — the runtime capability a module must detect before it will run. Every
gated module ships an honest "not available" screen, never a fake result. See
[guides/HARDWARE-GATING.md](guides/HARDWARE-GATING.md).

**Fidelity** — `v4.1.6` means the module exists in the upstream v4.1.6 menu tree
and its screen flow/strings are the target. `reconstructed` means upstream
publishes no source for that version, so behaviour comes from the README plus
strings recovered from official v4.0 firmware images; treat the exact flow as
provisional until compared against real hardware. `new` means the module has no
upstream counterpart and exists because Linux/CPZ can do it.

## Milestones

| # | Milestone | Exit condition |
| --- | --- | --- |
| M0 | Device truth | Wi-Fi chip + monitor/injection support, BlueZ version + BLE caps, touch presence, RAM budget, framebuffer/input paths recorded in `docs/DEVICE-NOTES.md` |
| M1 | Shell | Hierarchical menu, theme, keyboard navigation, settings, about, regulatory, first-run notice; builds and launches from APPLaunch |
| M2 | Visualisation | Spectrum + waterfall (`lv_canvas`) and RSSI time series (`lv_chart`) benchmarked on device, no leak over 10 minutes |
| M3 | Passive Tier A | Wi-Fi scanner + BLE scan working on the on-board radios, with loot export |
| M4 | Active Tier A | Active Wi-Fi/BLE modules, gated on verified injection capability and the authorized-use confirmation |
| M5 | Tier B | External-radio suites with detection and honest states |
| M6 | Tier C | OS-level tools |
| M7 | v4.x extras | Drone and Skimmer modules |
| M8 | Release | `.deb`, four 320×170 screenshots, docs complete, GitHub release; store submission only on explicit request |

M0 blocks M3 and M4. M1 blocks everything. Nothing in M4 may ship before the
authorized-use gate in [ETHICS.md](ETHICS.md) exists.

## Force-multiplier additions (staged 2026-12-15)

Added after a source-level teardown of Bruce CPZ, Bruce firmware, and Raspyjack
(see `docs/BUILD-PLAN.md` §Reference sources). These turn the empty module catalog
into a working toolkit and add power-user surfaces. Sequencing and per-item
acceptance criteria are in `docs/BUILD-PLAN.md`; all are `todo` and independent of
the milestones above.

| Item | Status | Effort | Notes |
| --- | --- | --- | --- |
| ProcessRunner + data-driven tool catalog | `done` | M | Bruce CPZ pattern: fork+exec device binaries, stream output live; catalog is data (one entry per tool); capability-gated honest states; user scripts dir auto-discovered. Device-verified 2026-12-15 (`iw dev`, user script discovery). |
| Searchable / filterable menu | `done` | S | Raspyjack pattern; keyboard-driven (no touch on CPZ); pairs with the catalog. Device-verified 2026-12-15 (type-to-filter, ESC clear, focus/Enter). |
| Interactive terminal | `done` | M | In-app shell; leading `sudo ` runs as root; clean child exit. Device-verified 2026-12-15 (`sudo id` → uid=0). |
| Live Wi-Fi strength + battery status bar | `done` | S | Extend the titlebar/navbar; sysfs/procfs telemetry, no polling leak. Device-verified 2026-12-15 (Wi-Fi icon, battery %, clock). |

---

## Epic 0 — Foundation (M1)

| Item | Status | Effort | Notes |
| --- | --- | --- | --- |
| Hierarchical navigation (category → module list → module screen) | `wip` | M | Implemented (root → category → module, plus shell entries). Verified in the desktop simulator 2026-12-13; device run pending (M0). |
| Theme: dark purple base, pink→orange→teal→blue accents, WCAG AA text | `wip` | S | Implemented and switching live from Settings. Device legibility pending. |
| Keyboard navigation: arrows/D-pad, Enter, short Esc = back, long Esc = exit | `wip` | M | Implemented, including the long-press timer. Verified with simulated keys only; the real keypad is M0. See [guides/INPUT-AND-NAVIGATION.md](guides/INPUT-AND-NAVIGATION.md). |
| Framebuffer detection (no hard-coded `/dev/fb0`) | `wip` | S | `detect_framebuffer_device` honours `LV_LINUX_FBDEV_DEVICE`, then scans `/proc/fb` for `mipi`/`panel`/`lcd` excluding `hdmi`; `APP_FRAMEBUFFER_DEVICE` is only the last-resort fallback. Unit-tested; device run pending. |
| Title bar, navbar, toast, help popup wiring | `wip` | S | Wired into `BaseScreen` and the global shortcut controller. Device run pending. |
| Settings screen (brightness, screen timeout, colour mode, rotation, device info, PIN, language) | `wip` | M | Colour mode, accent theme (8), brightness, screen timeout (also idle auto-lock when PIN is set), rotation, PIN and read-only device info are implemented and persist atomically (0600). i18n/language selection remains open. |
| About screen: version, armed-module list, regulatory e-label, attribution | `wip` | S | Implemented as a scrollable block carrying the MIT lines from `NOTICE`. The regulatory line states that no e-label is encoded in this build. |
| First-run authorized-use notice + per-session active-module confirmation | `done` | S | First-run notice implemented; active Wi-Fi/portal modules exercise the `Confirming` authorized-use state (device-verified 2026-12-15). |
| i18n: English, Japanese, Simplified Chinese; follow system language | `todo` | M | CJK needs a CJK-capable LVGL font; Montserrat renders missing glyphs as boxes. |
| PIN lock | `done` | S | Salted SHA-256 4-digit PIN at startup plus idle auto-lock when a PIN is set. |
| Loot/export root on filesystem (eMMC + USB stick), streaming writes | `done` | M | Private 0600 loot tree under XDG data root or `$THREATMATRIX_LOOT`; atomic writes; `manifest.jsonl` SHA-256 chain of custody; export to a configured directory writes `SHA256SUMS`. No resident databases. |

## Epic 1 — Visualisation engine (M2)

| Item | Status | Effort | Notes |
| --- | --- | --- | --- |
| `waterfall_widget` — `lv_canvas`, ring buffer, palette LUT, AGC | `done` | L | A scrolling spectrogram is a pixel image; `lv_chart` cannot do it. `src/view/widgets/waterfall_widget.*`; O(width×height) per row, no per-frame allocation. |
| `spectrum_widget` — panadapter trace on `lv_canvas` | `done` | M | Window → magnitude → dB → palette; IIR averaging; manual/auto floor+ceiling. `src/view/widgets/spectrum_widget.*` + `src/model/spectrum_pipeline.*`. |
| `rssi_chart` — `lv_chart`, circular update, capped points | `done` | S | Decimate history; invalidate dirty regions only. `src/view/widgets/rssi_chart.*` (64-point circular series, per-point invalidate). |
| Feeds + Matrix screen wiring | `done` | M | `FeedSource` + `SyntheticFeed` + `parse_iw_link`/`IwLinkFeed` (`src/model/feed_source.*`); `MatrixScreen` (live RSSI from `iw link`, synthetic RF spectrum/waterfall labelled SYNTHETIC RF). Device-verified 2026-12-15. |
| On-device benchmark + 10-minute soak | `done` | S | Software rendering on a 1 GHz A53 is the bottleneck: every visualisation must be O(visible pixels). 2026-12-15: RSS flat 10.9–11.1 MB over 10 min; 3.3% of one core at ~6.7 fps (after fixing the shell's 100% `lv_delay_ms` busy-spin). |

## Epic 2 — Wi-Fi (Tier A, M3/M4)

Gate for passive modules: a Wi-Fi interface that can enter monitor mode.
Gate for active modules: **verified packet injection** plus the authorized-use
confirmation. Both are `blocked` on M0.

| Module | Fidelity | Status | Effort | Gate | Acceptance |
| --- | --- | --- | --- | --- | --- |
| WiFi Scanner | v4.1.6 | `done` | M | monitor mode | Lists APs with SSID/BSSID/channel/RSSI/encryption; select → detail; CSV/JSONL loot. Device-verified 2026-12-15 (`WifiScanScreen`). |
| Packet Monitor | v4.1.6 | `done` | M | monitor mode | Passive tcpdump monitor with token-based subtype classifier and per-channel counters; device-verified 2026-12-15. Live AP+client workspace (`WifiMonitorScreen`) via airodump-ng. |
| Probe Sniffer | v4.1.6 | `done` | M | monitor mode | Captures probe requests, groups by source MAC, shows requested SSIDs; CSV in loot. Device-verified 2026-12-15. |
| Station Scanner | v4.1.6 | `wip` | M | monitor mode | Monitor workspace lists clients (MAC, power, packets, probe) from airodump CSV; AP association grouping still to add. |
| SIGINT: EAPOL quality + hashcat export | v4.1.6 | `done` | S | monitor mode | EAPOL M1-M4 quality parser + Handshake tool converts captures to `.22000` via `hcxpcapngtool` (2026-12-21). |
| Wardriving WiGLE/GPX | new | `wip` | S | scan + GPS | GPS-optional CSV; with a GPS fix also writes WiGLE 1.4 CSV and GPX waypoints (2026-12-21). |
| Evil-twin detection | new | `done` | S | scan | Open AP cloning a secured SSID in range is flagged `!EVIL TWIN` in the scanner list/detail (2026-12-21). |
| Beacon Spammer | v4.1.6 | `blocked` | M | injection | Generates beacons from a configured list; stops cleanly; honest "no injection" state otherwise. |
| WiFi Deauther | v4.1.6 | `blocked` | M | injection | Targeted and broadcast deauth with a visible reason code; requires confirmation. |
| Auth Flood | v4.1.6 | `blocked` | M | injection | Auth-frame flood with rate control and a stop path. |
| Captive Portal | v4.1.6 | `blocked` | L | AP mode + hostapd/dnsmasq | Brings up an AP, serves a portal, records submitted credentials to loot. |

## Epic 3 — Bluetooth / BLE (Tier A, M3/M4)

Gate: BlueZ with a working HCI adapter. Active modules additionally require the
authorized-use confirmation.

| Module | Fidelity | Status | Effort | Gate | Acceptance |
| --- | --- | --- | --- | --- | --- |
| BLE Scanner (GATT recon) | v4.1.6 (as part of BLE flows) | `wip` | M | BlueZ | `BleScanScreen` lists devices (address/type/RSSI/name) via btmgmt and saves CSV/JSONL; advert service decode + GATT enumerate still to add. Device-verified 2026-12-15. |
| BLE Beacon | v4.1.6 | `blocked` | M | BLE advertising | Emits configurable advertisement sets; stops cleanly. |
| BLE Spoofer | v4.1.6 | `blocked` | M | BLE advertising | Clones a selected device's advertisement; labelled as spoofed on screen. |
| BLE Predator | reconstructed | `blocked` | L | BLE + GATT | Device-class tracking flow reconstructed from README/strings; provisional until compared with hardware. |
| WhisperPair | reconstructed | `blocked` | L | BLE + GATT | Pairing-flow weakness module; provisional fidelity. |
| Airoha RACE | reconstructed | `blocked` | L | BLE + GATT | Vendor RACE protocol module; provisional fidelity. |
| Lunatic Fringe: Tracker Scan | reconstructed | `blocked` | M | BLE scan | Detects tracker-class advertisements. |
| Lunatic Fringe: AirTag Detect | reconstructed | `blocked` | M | BLE scan | Detects and lists AirTag-class beacons. |
| Lunatic Fringe: Phantom Flood | reconstructed | `blocked` | M | BLE advertising | Floods tracker-class advertisements; active. |
| Lunatic Fringe: AirTag Replay | reconstructed | `blocked` | M | BLE advertising | Replays a captured tracker advertisement; active. |
| Lunatic Fringe: AirTag Scream | reconstructed | `blocked` | M | BLE + GATT | Triggers the audible alert on a reachable tracker; active. |
| SkeletonKey | reconstructed | `blocked` | L | BLE + GATT | Provisional fidelity. |
| KARR | reconstructed | `blocked` | L | BLE + GATT | Provisional fidelity. |

## Epic 4 — Jam Detect + SIGINT (Tier A, M3/M4)

| Module | Fidelity | Status | Effort | Gate | Acceptance |
| --- | --- | --- | --- | --- | --- |
| Jam Detect: WiFi Guardian | v4.1.6 | `blocked` | M | monitor mode | Detects abnormal deauth/disassoc rates and reports the source; passive. |
| Jam Detect: SubGHz Sentinel | v4.1.6 | `blocked` | M | CC1101 (Tier B) | Honest "module required" until CC1101 is attached. |
| Jam Detect: 2.4GHz Watchdog | v4.1.6 | `blocked` | M | NRF24 (Tier B) | Honest "module required" until NRF24 is attached. |
| Jam Detect: Full Spectrum | v4.1.6 | `blocked` | L | all three | Aggregates the three detectors; degrades to whichever are present. |
| SIGINT: EAPOL Capture | v4.1.6 | `wip` | M | monitor mode | Monitor workspace saves pcap + CSV captures to loot; EAPOL quality check and hashcat conversion still to add. |
| SIGINT: Karma Attack | v4.1.6 | `blocked` | L | AP mode + injection | Rogue AP responding to probes; active, confirmation-gated. |
| SIGINT: Wardriving | v4.1.6 | `blocked` | M | monitor mode + GPS optional | Streams GPS-tagged AP observations to CSV; works without GPS, tagged as untagged. |
| SIGINT: IoT Recon | v4.1.6 | `blocked` | M | monitor mode | Identifies IoT-class devices from observed traffic patterns. |
| SIGINT: Loot | v4.1.6 | `wip` | M | filesystem | `LootScreen` lists files/sizes with capped preview; export writes SHA-256 checksums; delete still to add. |
| SIGINT: Flockjaw | reconstructed | `blocked` | L | monitor mode | Provisional fidelity. |

## Epic 5 — External radio hardware (Tier B, M5)

All of these need hardware the Cardputer Zero does not carry. Each ships
detection plus the upstream-style "NO MODULE DETECTED" screen. Attachment path
(SPI/GPIO header vs USB adapter) is an M0 question.

| Suite | Modules | Status | Effort | Gate |
| --- | --- | --- | --- | --- |
| 2.4 GHz (NRF24) | Scanner, Spectrum Analyzer, NRF Sniffer, MouseJack | `blocked` | L | NRF24L01+ over SPI or USB-SPI |
| Sub-GHz (CC1101) | Replay Attack, Brute Force, Spectrum Analyzer, Saved Profile, Tesla Charge, `.sub` Read | `blocked` | L | CC1101 over SPI or USB-SPI |
| RFID / NFC | Card Scanner, Card Reader, Card Clone, Key Brute Force, Card Emulate, NTAG Tools | `blocked` | L | PN532 / Chameleon Ultra / ST25R3916 |
| GPS | Position feed for wardriving | `blocked` | M | USB or UART GPS |
| IR | Transmit/receive | `wip` | M | `/dev/lirc0` TX + `/dev/lirc1` RX overlays loaded; catalog IR features + receive tool added; decode/send/TV-B-Gone still to add. |

## Epic 6 — OS-level tools (Tier C, M6)

| Module | Fidelity | Status | Effort | Notes |
| --- | --- | --- | --- | --- |
| Serial Monitor | v4.1.6 | `done` | M | Catalog tools: ttyS0 @9600/115200 raw monitor (device-verified hardware path). |
| Update Firmware | v4.1.6 | `todo` | M | Maps to `.deb`/APPLaunch update, not ESP OTA. Must not brick: stage, verify, then swap. |
| Radio Test | `wip` | S | `System > Radio test` runs a device self-check (Wi-Fi modes per PHY, rfkill, Bluetooth, IR, serial, SPI, I2C, GPS, USB, memory, injection marker); compiled capability probes also feed gating. |
| Touch Calibrate | v4.1.6 | `blocked` | S | Only if M0 finds a touch controller; otherwise the entry is omitted, not faked. |

## Epic 7 — v4.x extras (M7)

| Module | Fidelity | Status | Effort | Notes |
| --- | --- | --- | --- | --- |
| Drone: Drone Detect | reconstructed | `blocked` | M | Remote-ID detection over BLE/Wi-Fi; passive. |
| Drone: RID Spoof | reconstructed | `blocked` | M | Active; confirmation-gated. |
| Drone: Drone Deauth | reconstructed | `blocked` | M | Active; requires injection. |
| Drone: Shadow HoodWink | reconstructed | `blocked` | L | Provisional fidelity. |
| Skimmer: Hunt (BETA) | reconstructed | `blocked` | L | Upstream marks it beta; keep that label. |

## Epic 8 — Release engineering (M8)

| Item | Status | Effort | Notes |
| --- | --- | --- | --- |
| `.deb` install → APPLaunch entry with icon → launch → return | `wip` | S | Installed and launched on FogoPuter 2026-12-21; APPLaunch user service restarted; post-reboot check still open. |
| Four clean 320×170 screenshots from the device framebuffer | `done` | S | `screenshot/device-root.png`, `device-wifi-scan.png`, `device-ble-scan.png`, `device-radio-test.png` (raw 320×170 framebuffer captures). |
| `app-builder.json` store copy re-reviewed against the shipped build | `done` | S | Description refreshed 2026-12-21; lists implemented/gated modules and avoids unimplemented claims. |
| `share_code` chosen at submission time | `todo` | S | 4 alphanumerics, unique store-wide, cannot be rotated later. |
| GitHub release with `.deb` + checksums | `todo` | S | |
| Application Store submission | `deferred` | S | Only on explicit request; active modules may be rejected in review. |
| CI: format + desktop build + host tests; add device cross build | `wip` | M | CI now runs host tests; the AArch64 package job needs the shared CM0 BSP sysroot and still runs locally via `cpz-cmake`. |
| Contributor guide + issue templates | `todo` | S | |

## Open questions

1. **Does the CM0's on-board Wi-Fi support monitor mode and injection?** Decides
   whether Beacon Spammer, Deauther, Auth Flood, Karma and Drone Deauth exist
   on-board, degrade to scan-only, or require a USB injection-capable dongle.
   Answered by M0; nothing in Epic 2/4 active scope may be committed before it.
2. **Which external-radio attachment paths does the device expose?** SPI/GPIO
   header, USB, or neither. Decides Tier B feasibility and the wording of the
   "module required" screens.
3. **Is there a touch controller?** Decides whether touch mirroring and Touch
   Calibrate exist at all.
4. **RAM headroom with LVGL + BlueZ + hostapd resident.** Target: stay under
   ~120 MB RSS; measure before adding resident state.
5. **Fidelity of reconstructed v4.x modules.** Without upstream source, the
   only ground truth is the README plus firmware strings. A side-by-side
   against real CYD hardware would settle it.
