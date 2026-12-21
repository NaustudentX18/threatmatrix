# Threat Matrix handover - 2026-12-21 (build-chat edition)

State as of the end of the 2026-12-21 polish+M2-surface session. Everything
below was verified live this session. This file is the starting point for the
next build chat; read it fully before touching code.

## What Threat Matrix is

LVGL 9.5 C++17 security-testing suite for the M5Stack Cardputer Zero (CPZ),
launched through APPLaunch. GPL-3.0 lineage per app-builder.json - personal
use only, no store publish without Forest asking.

## Host facts (verified 2026-12-21)

- Repo: `~/Work/projects/threatmatrix`, branch `main`, remote
  `origin = https://github.com/NaustudentX18/threatmatrix.git`.
- Working tree: **clean**. HEAD `b36791e` pushed to origin/main.
- Host tests: `./build/linux-x86-64/Debug/threatmatrix_tests` - **92/92 pass**.
- Cross build: `build/cp0-cross` (Debug, aarch64) builds clean.
- Device .deb: `dist/threatmatrix_0.1.0_rev1_arm64.deb` (2,071,794 B,
  md5 `a480fb3f93e786ca7ea9a2545a8696b5`), installed on FogoPuter and
  md5-verified, app smoke-ran on /dev/fb0, APPLaunch user service active.
  Packaging strips the binary (POST_BUILD copy + ${CMAKE_STRIP} in
  `cmake/cm0-package.cmake`); build tree keeps unstripped symbols for gdb.
- Device access: `ssh fogo@FogoPuter` (per `~/.agents/cpz/HANDOVER.md`).
  `APPLaunch.service` is a **user** systemd service - `sudo systemctl restart
  APPLaunch.service` fails with "Unit not found"; use
  `systemctl --user restart APPLaunch.service`.

## Done this session (2026-12-21)

- P1 catalog icons: `view::ICON_*` constants in `src/view/ui_const.h`, wired
  through all `src/app/catalog/*.cpp` and FocusList glyph binding.
- P2 accent theme selection: `model::AccentThemeId` persisted as
  `display.accent`; global `::reactive::ColorSubject` +
  `theme_accent()`/`set_theme_accent()`; `BaseViewModel::accent_subject()` +
  `set_accent()`; live bindings `bind_theme_focus_border` /
  `bind_theme_accent_text`; Settings "Accent theme" row; chart trace
  recolors via observer. Accent set later extended to pink/orange/teal/blue/
  violet/emerald/amber/cyan (commit `b36791e`).
- P4 module_catalog split into per-category files (`src/app/catalog/*.cpp`)
  + `catalog_scripts.h`.
- P3/P5 GUI cleanup, first-run wizard, help popups: wired into the shell.
- Strip-on-package (deb 7.15 MB -> 2.07 MB).

### Gotchas that cost compile cycles this session

1. Inside `namespace view`, a bare `reactive::` resolves to `view::reactive`
   (which does not exist). Always write `::reactive::` in view-layer files.
2. `install(FILES ...)` takes `PERMISSIONS`, not `FILE_PERMISSIONS`
   (that one is for `install(DIRECTORY)`).
3. CPack DEB archives the build-tree binary as-is; stripping must happen via
   `add_custom_command(TARGET ... POST_BUILD)` copy+strip into
   `${APP_GENERATED_DIR}` and `install(FILES <stripped>)` - an
   `install(CODE ...)` hook does not fire for CPack DEB.

## Rules for the next chat

- Read `skill://cardputer-zero-application` and `skill://cardputer-zero`
  before device or app work (hard requirement).
- Never commit/push/publish without asking (hard rule).
- Device: resolve by MAC `f0:40:af:90:71:42`, not remembered IP.
  (`ssh fogo@FogoPuter` is the documented access; it worked this session.)
- No NEON asm on host cross builds (host GCC 16 vs BSP GCC 14 headers).
- Do not re-apply perf tuning (already done 2026-09-14, see AGENTS.md).
- Prefer terminal/log/hash evidence over image attachments (screenshots
  repeatedly trigger provider HTTP 400).

## Remaining work to a fully working, polished app

Priority order agreed with Forest 2026-12-21. Full detail lives in
`docs/GAP-ANALYSIS.md` and `docs/ROADMAP.md`; this is the execution list.

### A. Active Tier A (M4) - biggest functional gap, all injection-gated
- A1. **Injection verification gate** - prove raw TX on wlan1 in a controlled
  lab (canary frame), then flip `wifi_inject`. Nothing in M4 ships before this.
- A2. WiFi Deauther - targeted/broadcast, reason code, start/stop, confirmation.
- A3. Beacon Spammer - SSID pool, clean stop, honest "no injection" state.
- A4. Auth/assoc flood - rate-controlled with stop path.
- A5. Evil Portal / Captive Portal - hostapd+dnsmasq, credential capture to
  loot, teardown restores uplink.
- A6. Karma / rogue AP - probe-response, confirmation-gated.
- A7. BLE active suite - beacon flood, spoofer/replay, BLE HID/BadUSB-Ducky.

### B. Hardware suites (M5)
- B1. CC1101 Sub-GHz - real spectrum/waterfall feed (replaces SYNTHETIC
  label), OOK/ASK decode, .sub record/replay, presets.
- B2. NFC/RFID - scan/clone/emulate across ST25R3916/PN532/MFRC522 as present.
- B3. GPS/LoRa cap - fix feed, wardriving tagging, MeshCore capture.
- B4. NRF24 + SDR - detect, honest "NO MODULE DETECTED" otherwise.
- B5. IR completion - decode/send/TV-B-Gone DB (RX/TX path already live).
- B6. USB-C OTG/BadUSB + stealth mode.

### C. Passive recon gaps
- C1. Probe sniffer (MAC-grouped probe requests).
- C2. Per-channel packet monitor counters/rates + station->AP grouping.
- C3. WiFi Guardian / jam detect (deauth flood, evil twin, rogue AP).
- C4. EAPOL quality check + hashcat .22000 conversion.
- C5. Wardriving + GPS integration (WiGLE CSV/GPX, works untagged).
- C6. BLE advert decode + GATT enumerate (iBeacon/Eddystone/AirTag/Flock).
- C7. PCAP analysis (tshark/capinfos summaries, export).

### D. Daily-driver safety & workflow
- D1. PIN/device lock + idle lock.
- D2. i18n EN/JA/ZH (needs CJK LVGL font).
- D3. Loot export paths (USB/SCP/WebUI) + sha256 manifest.
- D4. Reports/engagements (scope+authz record, Markdown/HTML export).
- D5. WebUI/remote (off by default, PIN auth) - optional, largest build.
- D6. Panic stop-all + crash cleanup verification (restore monitor/hostapd/
  iptables on quit).

### E. Release engineering (M8) + quality
- E1. Four 320x170 device screenshots, app-builder copy refresh, share_code,
  GitHub release with checksums.
- E2. CI: format + desktop build + AArch64 package job.
- E3. Quality gates: 10-min soak re-run, per-screen RSS/CPU benchmarks,
  crash-cleanup tests, device regression runbook.
- E4. Update Firmware module (stage->verify->swap) + Radio Test self-check.
- Store submission only on explicit request.

### Open questions to settle first
- Injection on wlan1 unverified (blocks all of A).
- No touch controller (Touch Calibrate omitted, not faked).
- RAM headroom with hostapd+BlueZ resident unmeasured.

### Suggested order
A1 -> A2-A4 -> C2/C3 -> B1 -> D1/D6 -> E1-E3. D5 WebUI is optional.

## Verification expectations

- Every new feature: host tests pass (`threatmatrix_tests`), cross build
  clean, then device verification on FogoPuter before calling it done.
- Device evidence via terminal/log/hash, not screenshots.
- No commits/pushes unless Forest asks.