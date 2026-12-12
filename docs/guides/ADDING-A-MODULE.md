# Adding a module

A module is one job, one screen, one honest capability state. The architecture
is MVVM with reactive bindings; keep radio I/O off the UI thread.

## Layout

```
src/
  model/        pure state + radio backends (nl80211/iw, BlueZ, SPI modules)
  viewmodel/    lv_subjects, one per bindable value; no LVGL widget calls
  view/
    screens/    one screen per module + menu + settings + about
    widgets/    navbar, titlebar, toast, help_popup, spectrum/waterfall/rssi
  platform/     linux_input, device_status, hardware detection
  reactive/     subjects/bindings
```

Rules that keep the boundaries honest:

- **model** never calls LVGL. It owns state and the radio backend behind an
  interface, so a module can run against the on-board radio, an attached
  USB/GPIO module, or nothing at all.
- **viewmodel** exposes `lv_subject`s. It contains no widget construction.
- **view** binds to subjects and sends user intent to the viewmodel.
- **platform** owns device discovery: framebuffer, evdev, capability detection.
- Radio work happens off the UI thread; the UI thread only reads subjects.

## Checklist for a new module

1. **Roadmap entry.** Add or update the row in `docs/ROADMAP.md` with gate,
   effort and acceptance. If it transmits, mark it active and read
   `docs/ETHICS.md`.
2. **Capability.** Declare the capability the module needs (see
   [HARDWARE-GATING.md](HARDWARE-GATING.md)). Detection runs at startup and on
   hotplug; the screen reads the detected capability and never assumes.
3. **Model.** Backend interface + a pure state struct. Stream results; do not
   accumulate unbounded history in RAM.
4. **Viewmodel.** One subject per displayed value. No widget calls.
5. **Screen.** 320×170, full-screen root, scrolling disabled unless the content
   genuinely scrolls. Compact typography: Montserrat 10 body, 12 for numeric
   emphasis, 14 for titles only. CJK text needs a CJK-capable font.
6. **States.** Implement all four: `unavailable` (gate false), `starting`,
   `running`, `failed` (with what failed and what to do). No spinner without a
   real progress signal.
7. **Input.** Keyboard-first: arrows/D-pad move, Enter selects, short Esc goes
   back one level, long Esc exits. Every action must be reachable without touch.
8. **Loot.** If the module captures anything, write it to the loot root as a
   stream with a stable, documented format. Never hold a capture in memory.
9. **Stop path.** Any long-running or active module must stop cleanly on Esc,
   on screen change, and on `SIGINT`, releasing the radio and the framebuffer.
10. **Verify on device.** Build, install, launch, exercise every state
    including the unavailable one, and measure RSS.

## Fidelity

If the module exists upstream (v4.1.6 menu tree), match its screen flow,
statuses and loot format, and note the upstream module name in the screen's doc
comment. If the behaviour had to be reconstructed from the README or firmware
strings, say so in the comment — see `NOTICE`.

## What not to do

- No fake progress, no placeholder "working" screens, no silent fallbacks that
  pretend a capability exists.
- No resident databases or in-memory capture buffers.
- No `EVIOCGRAB` on the shared evdev device unless release on exit is
  guaranteed.
- No debug bypass of a capability gate in a release build.
