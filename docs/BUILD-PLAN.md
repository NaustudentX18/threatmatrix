# Threat Matrix — full build plan (staged 2026-12-15)

This is the execution plan for the **next chat session**: one pass, in order of
need. Scope authority stays `ROADMAP.md`; design rationale stays `PLAN.md`. This
file is the *sequence + acceptance criteria* — what to build, in what order, and
how each item is proven done.

Forest's decision (2026-12-15): build **M2 + all four force-multiplier additions**
(ProcessRunner tool catalog, searchable menu, interactive terminal, live Wi-Fi/battery
status bar) in one build session. No REA binary teardown needed — the reference apps
are open-source and were torn apart at source level (see §Reference sources).

## Order of need (and why)

The five items are mutually independent (no item blocks another), so the order is a
value/risk decision, not a dependency chain. It is ordered to deliver the app's most
acute need first, with the lowest-risk proven patterns, and to save the largest,
riskiest build (M2 DSP) for after the build/test loop is warm.

| # | Item | Why here | Effort | Risk |
| --- | --- | --- | --- | --- |
| 1 | **ProcessRunner + data-driven tool catalog** | The app's most acute hole: the module catalog is empty, so it has *no working tools*. This is the single highest-leverage change — it makes Threat Matrix a working toolkit immediately. Bruce CPZ proves the exact pattern on CPZ; low risk. | M | Low |
| 2 | **Searchable / filterable menu** | Required the moment the catalog holds more than a handful of entries (item 1 fills it). Small, and it pairs with #1. | S | Low |
| 3 | **M2 visualisation engine** | The approved identity work (spectrum/waterfall/RSSI = the "Matrix"). Largest effort and the only real perf risk (software rendering on a 1 GHz A53), so it lands after the quick wins have warmed the build/test/benchmark loop. | L | Med |
| 4 | **Interactive terminal** | Independent power tool: full Linux CLI on the device. Medium effort, no dependencies. | M | Med |
| 5 | **Live Wi-Fi strength + battery status bar** | Cheap always-on telemetry; quick win, can slip in any time. | S | Low |

If Forest prefers a different order, reorder here — nothing below depends on a
specific sequence except that #2 is only useful after #1 populates the catalog.

## Build items and acceptance criteria

Every item follows the project's existing invariants: honest capability states (never
a fake result), authorized-use gate for anything that transmits, no resident databases
(~350 MB usable RAM), and the host/device verification steps in §Verification.

### 1. ProcessRunner + data-driven tool catalog
- **What:** a `platform::ProcessRunner` that `fork`s + `exec`s device binaries and
  streams stdout/stderr to a screen live (with a pollable stdin pipe — see Bruce's
  `btmgmt`/epoll note). A **data-driven** catalog: adding a tool is one data entry,
  no screen code. Capability-gated: a tool whose binary/interface is absent shows an
  honest "not installed / not available" state, never a crash or fake output.
- **User scripts:** auto-discover executables the user drops in a scripts dir
  (e.g. `~/.threatmatrix/scripts`) and list them, like Bruce's `~/.bruce/scripts`.
- **Acceptance:** launching a catalogued tool (e.g. `iw dev`, `bluetoothctl`) runs the
  real binary and streams its output; a missing tool shows the honest state; a user
  script appears in the list without a rebuild.
- **Reference pattern:** `~/Work/projects/bruce-cpz/src/platform/process_runner.cpp`,
  `src/model/tool_catalog.cpp` (data-driven `ToolAction` + `scan_scripts()`).

### 2. Searchable / filterable menu
- **What:** type-to-filter over the module/tool list. The Cardputer has no touch, so
  the filter is keyboard-driven (the existing held-key input router already tracks
  character input). Clear/reset path required.
- **Acceptance:** typing narrows the list live; Backspace/Esc clears; focus + Enter
  still work while filtered; no leak when the list rebuilds.
- **Reference pattern:** Raspyjack `_menu_filter` (`~/Work/projects/raspyjack-src`).

### 3. M2 visualisation engine
- **What:** DSP core (Hann window, FFT, magnitude→dB, IIR averaging, AGC floor/ceiling,
  palette LUT, waterfall ring buffer) → feeds (`FeedSource` interface, synthetic feed,
  real RSSI parser from `iw link`) → widgets (`rssi_chart` on `lv_chart`,
  `spectrum_widget` + `waterfall_widget` on `lv_canvas`).
- **Acceptance:** on-device benchmark; **no RSSI leak over a 10-minute soak**; every
  visualisation is O(visible pixels) (software rendering on a 1 GHz A53 is the
  bottleneck). Host tests green for DSP correctness before any widget work.
- **Scope:** `ROADMAP.md` Epic 1.

### 4. Interactive terminal
- **What:** an in-app shell screen. Commands run in-session; a leading `sudo ` runs as
  root (the device user has passwordless sudo); output streams; clean exit back to the
  shell.
- **Acceptance:** a command typed in-app executes and its output renders; `sudo `
  escalates; the screen exits cleanly without orphaning the child.
- **Reference pattern:** `~/Work/projects/bruce-cpz` terminal screen.

### 5. Live Wi-Fi strength + battery status bar
- **What:** extend the existing titlebar/navbar with live Wi-Fi link strength and
  battery %, read from sysfs/procfs (no resident polling leak).
- **Acceptance:** values update on device and refresh without a memory leak; honest
  "n/a" when the telemetry source is absent.

## Verification (every item, before it is called done)

1. **Host:** `ctest --test-dir build/linux-x86-64 -C Debug` — all tests green
   (note the `-C Debug`; the test target is config-gated). Add/extend host tests for
   any new pure logic (DSP, catalog parsing, filter).
2. **Cross-build:** `cpz-cmake` configure + AArch64 Release build; produce the `.deb`.
3. **Device:** install on FogoPuter (resolve by MAC `f0:40:af:90:71:42`, never a
   remembered IP). Before any second writer to `/dev/fb0`:
   `systemctl --user stop APPLaunch.service`, test, then restart it.
4. **Soak/benchmark:** for M2, a 10-minute RSS soak + on-device render benchmark.
5. **Visual proof:** a clean 320×170 framebuffer capture per changed screen (no
   emulator chrome).

## Reference sources (torn apart at source level, 2026-12-15)

- **Bruce CPZ port** (`~/Work/projects/bruce-cpz`) — the CPZ-native working pentest
  app; source of the ProcessRunner + data-driven catalog + terminal patterns.
- **Bruce firmware** (`~/Work/projects/bruce-src`) — ESP32 original; the deep feature
  set (deauth/evil-twin/PMKID/karma/BLE suite/sub-GHz/wire tools) that maps to our
  Epic 2–5 roadmap.
- **Raspyjack** (`~/Work/projects/raspyjack-src`) — Python; the searchable-menu and
  payload-catalog patterns.
- These are open-source, so source reading is the accurate teardown. REA was declined
  for binary verification (Forest, 2026-12-15); revisit only if a binary-only artifact
  needs checking.

## Do not (carry-forward invariants)

- Do not enable `LV_USE_DRAW_SW_ASM_NEON`.
- Do not point `CMAKE_SYSROOT` at `/usr/aarch64-linux-gnu`; use the BSP sysroot.
- Do not replace `libasound.so.2.0.0`.
- Do not hardcode a panel named `st7789v` or avoid `/dev/fb0`.
- Do not leave `APPLaunch.service` running while a second process writes `/dev/fb0`.
- Do not publish to the store unless Forest asks.
