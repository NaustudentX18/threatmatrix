# Threat Matrix — Implementation Plan (gold-standard edition)

Date: 2026-12-12 · Supersedes the "port it 1:1" framing in `halehound-cpd-reference/PORT-PLAN.md` with a *make it the best portable pentest tool it can be* framing. The 1:1 menu tree and MIT attribution from PORT-PLAN.md still apply; this plan adds the UX/visualization/engineering bar Forest asked for: "beautiful charts and wave analysis graphs… the whole fucking works… professional ethical hackers and pentesters all use this."

---

## 1. Mission

A wireless/BLE/RF security auditing toolkit that runs on Cardputer Zero (FogoPuter, CM0, 512 MB, 320×170, 46-key keyboard), that a working pentester would actually carry and trust. Three bars, all required:

1. **It works** — real radio operations, honest capability states, no fake progress.
2. **It's beautiful** — dark, high-contrast, data-dense but readable; charts and waterfall that look intentional, not bolted-on.
3. **It's easy to use** — keyboard-first, one consistent navigation pattern, progressive disclosure, zero mystery.

## 2. Research findings — what the gold standard actually does

Synthesized from: aircrack-ng suite, Kismet, Bettercap, Wireshark, Nmap, Flipper Zero (portable reference), UHSDR/GQRX/SDR# (RF visualization), LVGL 9.5 docs, and the ui-ux-pro-max design database.

**Feature set pentesters expect (non-negotiable):**
- Passive survey/discovery (scan, beacon/probe capture, channel occupancy, RSSI) — Kismet/airodump-ng class.
- Active audit workflows (deauth, auth flood, beacon spam, captive portal, Karma/EAPOL) — aircrack-ng/Bettercap class, *gated on injection capability*.
- BLE recon + spoof/clone (GATT scan, advertising, spoofed addresses) — Bettercap/NimBLE class.
- Capture + loot with export (pcap-ish dumps, wardriving CSV, key tables) — every serious tool persists results.
- Honest regulatory/ethical screens (FCC ID / e-label, "use only on systems you own").

**What makes them the gold standard (the UX bar):**
- **Focused modules, one job each.** aircrack-ng is a suite of single-purpose tools, not one god-binary. Each Threat Matrix module does one thing and reports it clearly.
- **Honest capability states.** Flipper and Kismet show "module required / no device" instead of pretending. This is the single biggest trust signal. Hardware is *detected*, never assumed.
- **Progressive disclosure.** One question per screen; detail on demand. Kismet's density is earned by layering, not dumped.
- **Immediate feedback.** Every action confirms on-screen within a frame; long ops show real progress, never a spinner of lies.
- **Keyboard/button-first on portable hardware.** Flipper's entire UI is button-driven menus + dialogs. CPZ has a 46-key keyboard and (TBD) no touch — the UI must be drivable without touching the screen.

**Best implementation technique (the engineering bar):**
- **Waterfall/spectrogram = LVGL `lv_canvas`, not `lv_chart`.** A waterfall is a scrolling pixel image (freq × time, color = intensity). `lv_chart` is a line/series widget and cannot scroll a spectrogram; the forum record is explicit that high-frequency plotting kills it. Canvas gives direct pixel-buffer control: render each FFT row as a colored scanline, push it onto a ring buffer, scroll via `memmove` or ring-index redraw. This is exactly how UHSDR/GQRX do it (ring buffer + palette + AGC + magnify).
- **Time-series (RSSI-over-time, channel occupancy) = `lv_chart` with circular update mode**, capped point counts, decimated. Cheap and native.
- **FFT pipeline:** window (Hann/Hamming precomputed coefficients) → magnitude → dB → palette LUT (64 entries) → display. Averaging (IIR) to tame noise variance. Auto or manual dB floor/ceiling. This is the standard SDR chain; nothing exotic.
- **Performance discipline:** 512 MB total / ~350 usable. Stream, never hold resident databases. Double-buffer the display; invalidate only dirty regions; cap chart point counts; downsample history on scroll. LVGL software rendering on a 1 GHz A53 is the bottleneck — every visualization must be O(visible pixels), not O(history).
- **MVVM + reactive bindings** (already in the scaffold): model = pure state + radio backends; viewmodel = lv_subjects; view = screens/widgets bound to subjects. Keep radio I/O off the UI thread.

## 3. Design decisions (need Forest's sign-off)

| # | Decision | Recommendation | Why |
| :-- | :-- | :-- | :-- |
| D1 | Navigation model | **Hierarchical menu** (category → module list → module screen), one consistent pattern everywhere | Flipper's proven model; flat demo enum won't scale to ~40 modules |
| D2 | Input | **Keyboard-first** (D-pad/arrows + Enter + Esc), touch mirrored *only if* device confirms touch | CPZ is a keyboard device; don't design for touch that may not exist |
| D3 | Visualization engine | **`lv_canvas` waterfall** + **`lv_chart` time-series** + custom draw events | Matches gold-standard SDR UX; canvas is the only correct tool for spectrograms |
| D4 | Hardware gating | **Detect-and-honest-state** for every radio module (NRF24, CC1101, PN532, WiFi inject, BLE) | Trust signal; matches Flipper/Kismet; avoids fake "working" screens |
| D5 | Theme | Dark purple base + pink→orange→teal→blue gradient accents (branding), high-contrast text, WCAG AA | Forest's branding + pro-aesthetic bar |
| D6 | Scope order | **Tier A first** (Linux-radio modules), Tier B/C gated | Biggest risk (WiFi monitor/injection) resolved before committing scope |
| D7 | Fidelity | 1:1 menu tree + strings + MIT attribution; *improve* only where CPZ is strictly better (e.g. real filesystem loot) | "like for like" was Forest's ask; improvement must not break fidelity |

## 4. Architecture

```
src/
  model/        pure state + radio backends (nl80211/iw, BlueZ, SPI modules)
  viewmodel/    lv_subjects, one per bindable value; no LVGL widget calls
  view/
    screens/    one screen per module + menu + settings + about
    widgets/    navbar, titlebar, toast, help_popup, icon_button (scaffold) +
                spectrum_widget (canvas), waterfall_widget (canvas), rssi_chart (lv_chart)
  platform/     linux_input, device_status, hardware detection
  reactive/     subjects/bindings (scaffold)
```

- Radio backends live behind an interface so a module can run against the onboard radio *or* an attached USB/GPIO module, and degrade to an honest "module required" state.
- All captures/loot write to the filesystem (eMMC + USB stick), streaming — never resident.
- Hardware detection runs once at startup and on hotplug; every module screen reads the detected capability, never assumes.

## 5. Module tiers and roadmap

- **Tier A — runs on Linux radios (build first):** all 8 WiFi modules, all Bluetooth/BLE modules, Jam Detect (WiFi Guardian), SIGINT (EAPOL, Karma, wardriving, IoT recon, loot, Flockjaw), Settings, About. *Dependency: WiFi monitor-mode + injection verified on device.*
- **Tier B — needs external radio hardware:** NRF24 suite, CC1101 suite, RFID suite, GPS, IR. Implement detection + honest "NO MODULE DETECTED" state exactly like the original; support USB/GPIO attach where CPZ exposes it.
- **Tier C — OS-level:** Serial Monitor (UART), Update Firmware (.deb/APPLaunch), Radio Test, Touch Calibrate (only if touch exists).

## <br>6. Implementation phases

1. **Device verification (blocking).** On FogoPuter (resolve by MAC f0:40:af:90:71:42): WiFi chip + `iw list` monitor/injection support, BlueZ version + BLE capabilities, touch presence, GPIO/SPI/I2C header exposure, RAM budget. Everything downstream depends on this. *Do not commit Tier A scope until this is answered.*
2. **UI shell.** Replace the flat demo enum with hierarchical navigation (D1). Menu tree 1:1 from v4.1.6. Theme (D5). Keyboard nav (D2). PIN lock. Settings + About + regulatory e-label. Splash uses the full lockup; launcher icon is the mark alone (square 1:1 PNG).
3. **Visualization engine.** `waterfall_widget` (canvas, ring buffer, palette, AGC), `spectrum_widget` (canvas panadapter trace), `rssi_chart` (lv_chart circular). Performance-verified on device before any module depends on them.
4. **Tier A modules** against the Linux radio stack, each keeping the original's screen flow, statuses, and loot formats.
5. **Tier B/C modules** with hardware gating + honest states.
6. **Package + install.** `.desktop` (Terminal=false), app icon, `.deb` staging, install into `/usr/share/APPLaunch`, restart APPLaunch, verify launch/return/keyboard on device. `PUBLISH.md` from template; publish only if Forest asks.
7. **Fidelity + polish pass.** Side-by-side against original screens/strings; MIT attribution (Jesse C. Hale 2026, CiferTech 2023) in About + LICENSE.

## 7. Risks and mitigations

| Risk | Severity | Mitigation |
| :-- | :-- | :-- |
| WiFi monitor-mode + injection unsupported on CM0 chip | **Critical** — deauther/beacon-spammer/Karma/EAPOL/auth-flood all depend on it | Verify in phase 1; if absent, degrade those modules to scan-only + recommend a USB injection-capable dongle, honestly labeled |
| RAM (350 usable) with LVGL + BlueZ + hostapd resident | High | Stream everything; no resident DBs; cap buffers; measure RSS before shipping |
| Touch may not exist | Medium | Design keyboard-first (D2); mirror touch only if device confirms |
| No official v4.x source | Medium | v3.5.5 source + README + REA strings of official bins as fidelity target; on-device compare if Forest has a real CYD |
| LVGL software-render perf on 1 GHz A53 | Medium | O(visible-pixels) rendering; double buffer; dirty-region invalidate; bench the waterfall on device in phase 3 before building on it |
| Legal/ethical misuse | Low | Keep "use only on systems you own" + regulatory screens 1:1 |

## 8. Acceptance criteria

- Every module either performs its operation on detected hardware or shows an honest, labeled capability state. No fake screens.
- Waterfall scrolls smoothly at the target frame rate on device; RSSI chart updates live; neither leaks memory over a 10-minute session.
- Full navigation drivable from the keyboard alone; Esc behavior (short = back one level, long = exit) matches device convention.
- Menu tree, strings, and attribution match the 1:1 fidelity target.
- `.deb` installs, launches from APPLaunch, returns cleanly, and survives a reboot.