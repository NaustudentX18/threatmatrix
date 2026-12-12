# First-run build push

The ordered checklist from today's scaffold to a first real launch on
Cardputer Zero. The finish line for this push is **M3**: a packaged build that
launches from APPLaunch on hardware and performs real passive Wi-Fi and BLE
scanning. Active/attack modules are explicitly *not* in scope for this push —
they come after device verification and the authorized-use gate
([ETHICS.md](ETHICS.md)).

Scope reference: [ROADMAP.md](ROADMAP.md). Device runbook:
[guides/DEVICE-VERIFICATION.md](guides/DEVICE-VERIFICATION.md).

Legend: `[x]` done in this push · `[ ]` open · `[!]` blocked on the device being
reachable.

---

## Phase 0 — Repository, identity, brand, docs

- [x] Rename project to `threatmatrix` (CMake project, binary, package, config
      paths, log tag, SDL title, screenshot prefix).
- [x] Fix Debian package name to the project slug; stop deriving it from the
      display name (it slugified to `threat-matrix` and mismatched
      `app-builder.json`).
- [x] Turn off the optional systemd autostart service
      (`APP_INSTALL_SYSTEMD_SERVICE OFF`) — a pentest tool must not autostart.
- [x] Reset version to `0.1.0` (the scaffold carried the template's `0.2.1`).
- [x] Set a real maintainer, package description and `source_repo`.
- [x] Replace the template `README.md`; add `LICENSE` with upstream copyright
      lines, `NOTICE`, `docs/ETHICS.md`, `PUBLISH.md`.
- [x] Fill `app-builder.json` store copy honestly; leave `share_code` and
      screenshots as explicit TODOs (they are submission-time items).
- [x] Commit the BSP-sysroot `-nostdinc` toolchain fix.
- [x] Move the implementation plan to `docs/PLAN.md`.
- [x] Write `docs/ROADMAP.md` and the `docs/guides/` set.
- [x] Brand kit under `assets/logo/` (mark, lockup, mono; 256/512/1024 PNGs).
- [ ] Add `CONTRIBUTING.md`, issue templates, and a PR checklist that enforces
      the gating rule for active modules.
- [ ] Add a CI job for the AArch64 package build (today CI covers format +
      desktop only).

## Phase 1 — Device truth (M0, blocking)

- [!] Bring FogoPuter online and resolve it **by MAC** `f0:40:af:90:71:42`,
      never by a remembered IP.
- [!] Run the snapshot script and the checks in
      [guides/DEVICE-VERIFICATION.md](guides/DEVICE-VERIFICATION.md).
- [!] Record results in `docs/DEVICE-NOTES.md`: Wi-Fi chip + driver, `iw list`
      monitor/injection support, BlueZ version and BLE capabilities, touch
      presence, `/proc/fb` mapping, keyboard evdev path, free RAM, exposed
      SPI/I2C/UART/USB paths.
- [!] Decide and write down: on-board active modules possible **yes/no**. If
      no, update ROADMAP Epic 2/4 to scan-only + supported USB dongle, and say
      so in the README.
- [ ] Fix framebuffer selection: stop defaulting to `/dev/fb0`; scan `/proc/fb`
      for the panel (`mipi`/`panel`/`lcd`, excluding `hdmi`) and honour
      `LV_LINUX_FBDEV_DEVICE`.
- [ ] Confirm the LVGL NEON draw-ASM setting stays **off** for this host's
      cross toolchain (BSP GCC 14 `arm_neon.h` vs host GCC 16).

## Phase 2 — Application shell (M1)

- [ ] Replace the template demo screens with the hierarchical shell:
      category list → module list → module screen.
- [ ] Build the menu tree from the v4.1.6 taxonomy in ROADMAP; every entry
      resolves to a real screen or an honest state — no dead entries.
- [ ] Theme: dark purple base, pink→orange→teal→blue accents; verify text
      contrast at 320×170 with the real font sizes.
- [ ] Keyboard navigation: arrows/D-pad, Enter to select, **short Esc = back
      one level, long Esc = exit the app**; verify long-press works without key
      repeat.
- [ ] Wire title bar, navbar, toast and help popup into every screen.
- [ ] Settings: brightness, screen timeout, colour mode, rotation, device
      info, PIN, language.
- [ ] About: version, armed-module list, regulatory e-label, upstream MIT
      notices.
- [ ] First-run authorized-use notice (explicit key press to acknowledge).
- [ ] i18n EN/JA/ZH-CN following system language; CJK-capable font enabled and
      verified on the framebuffer build (no square boxes).
- [ ] Loot root on the filesystem with streaming writes; verify a USB stick is
      picked up when present.
- [ ] Handle `SIGINT` cleanly (APPLaunch sends it on long Home) and release the
      framebuffer and evdev device on exit.

## Phase 3 — Packaging and first launch

- [ ] `cmake --workflow --preset cp0-cross-package` produces
      `dist/threatmatrix_0.1.0_rev1_arm64.deb`.
- [ ] `file` on the binary reports AArch64; `dpkg-deb -I` shows Package,
      Version, Architecture, Maintainer.
- [ ] Package contains `/usr/bin/threatmatrix`,
      `/usr/share/APPLaunch/applications/threatmatrix.desktop`, and
      `/usr/share/APPLaunch/share/images/threatmatrix.png`.
- [ ] `.desktop` has exact `[Desktop Entry]`, non-empty `Name`/`Exec`/`Icon`,
      `Terminal=false`, and no arguments in `Exec`.
- [ ] Install on device; `sudo systemctl restart APPLaunch.service`.
- [ ] Entry appears in the launcher **with the icon**; launching it shows the
      app on the 320×170 panel (not HDMI).
- [ ] Keyboard works inside the app; Esc returns to the launcher cleanly.
- [ ] Survives a reboot: entry still present, app still launches.
- [ ] Measure RSS while idle and while navigating; keep under ~120 MB.
- [ ] `cmake -P .agents/skills/cardputerzero-package-release/scripts/validate_app_builder.cmake`
      passes, or its failures are all documented submission-time items
      (`share_code`, screenshots).

## Phase 4 — Visualisation engine (M2)

- [ ] `waterfall_widget`: `lv_canvas`, ring buffer, 64-entry palette LUT, AGC,
      manual/auto dB floor and ceiling.
- [ ] `spectrum_widget`: panadapter trace with window → magnitude → dB and IIR
      averaging.
- [ ] `rssi_chart`: `lv_chart`, circular update, capped and decimated points.
- [ ] Benchmark on device: target frame rate met with a live source; rendering
      cost is O(visible pixels), not O(history).
- [ ] 10-minute soak: no growth in RSS, no dropped-frame cliff.
- [ ] Dirty-region invalidation only; no full-screen redraw per frame.

## Phase 5 — Passive Tier A (M3 — the finish line)

- [ ] Wi-Fi scanner against nl80211/mac80211: monitor mode up, AP list with
      SSID/BSSID/channel/RSSI/encryption, live update, detail view.
- [ ] Probe sniffer and station scanner.
- [ ] BLE scan via BlueZ: devices with address/name/RSSI/services; GATT
      enumerate on select.
- [ ] Jam Detect: WiFi Guardian (passive deauth/disassoc rate anomaly).
- [ ] SIGINT: EAPOL capture, wardriving CSV (GPS optional, tagged when absent),
      loot browser.
- [ ] Every module writes loot to the filesystem as a stream; nothing resident.
- [ ] Every module shows an honest state when its capability is missing.
- [ ] Radio I/O off the UI thread; no blocking calls in LVGL callbacks.
- [ ] Full keyboard-only walkthrough of every implemented screen.
- [ ] Rebuild, reinstall, relaunch on device; re-run the Phase 3 checks.

## Phase 6 — Active Tier A (M4, after the gate exists)

- [ ] Authorized-use confirmation per session before any active module runs.
- [ ] Capability gate: active modules refuse to start without verified
      injection (or BLE advertising, as applicable).
- [ ] Beacon Spammer, WiFi Deauther, Auth Flood, Captive Portal.
- [ ] BLE Beacon, BLE Spoofer.
- [ ] Karma, and the active Lunatic Fringe modules.
- [ ] Each active module has a stop path that always works, including on Esc.
- [ ] Re-verify: no active module is reachable when its gate is false, and no
      debug bypass ships in release builds.

## Phase 7 — Tier B / Tier C / extras

- [ ] NRF24 suite with detection + "NO MODULE DETECTED".
- [ ] CC1101 suite, including `.sub` read and saved profiles.
- [ ] RFID/NFC suite (PN532 / Chameleon Ultra / ST25R3916).
- [ ] GPS feed and IR.
- [ ] Serial Monitor, in-app update (staged, verified, reversible), Radio Test.
- [ ] Touch Calibrate **only if** M0 found a touch controller; otherwise omit
      the entry.
- [ ] Drone and Skimmer modules (reconstructed fidelity; label them as such).

## Phase 8 — Release (M8)

- [ ] Four clean 320×170 screenshots from the device framebuffer, distinct
      screens, no chrome or padding.
- [ ] Re-review `app-builder.json` copy against what the build actually does.
- [ ] Choose `share_code` (4 alphanumerics, unique, never rotated).
- [ ] GitHub release: `.deb` + SHA256SUMS + install instructions.
- [ ] Update `PUBLISH.md` with the real package path and parsed control fields.
- [ ] Application Store submission **only on explicit request**.

## Polish pass (do before declaring the first run good)

- [ ] Every screen fits 320×170 with the real fonts: no clipped text, no
      scrolling where none is intended.
- [ ] Consistent back behaviour and focus highlight on every list.
- [ ] Long operations show real progress; no spinner without a real signal.
- [ ] Error states say what failed and what to do, not just an errno.
- [ ] No stale template strings, names, or screenshots anywhere in the repo.
- [ ] `git grep -i 'template\|threat-matrix'` returns only intentional hits.
- [ ] Docs match the build: commands in README/guides actually run.
