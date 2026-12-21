# Shell contract

The rules every screen, widget and module in Threat Matrix follows. Read this
before adding code; `ADDING-A-MODULE.md` covers the module checklist and
`HARDWARE-GATING.md` covers the honesty rules.

## Layout

```
src/
  app/         lifecycle, screen stack, settings store, module catalog
  model/       pure state: settings, module registry, radio backends
  platform/    device discovery: framebuffer, input, capabilities, paths
  reactive/    lv_subject wrappers and bindings
  view/
    screens/   one screen per destination; base_screen.h is the shell chrome
    widgets/   focus_list, titlebar, navbar, toast, help_popup, visualisations
  viewmodel/   shell-wide bindable state
tests/         host unit tests (ctest preset linux-x86-64-dbg)
```

## Screen lifecycle

`screen::BaseScreen` owns the 320×170 chrome: title bar, content area, hint
bar. The shell (`app::ScreenManager`) drives four hooks:

| Hook | When | Use |
| --- | --- | --- |
| constructor + `init()` | screen is created | build widgets only |
| `on_open()` | screen is loaded and visible | start work, probe capabilities |
| `on_resume()` | a deeper screen was popped | re-take keyboard focus |
| `on_close()` | before the screen is destroyed | stop radios, threads, files |

Never start work in a constructor and never release resources in a
destructor: virtual dispatch does not reach the derived class there.

`handle_back()` lets a screen consume a short Esc (closing a modal, for
example). Returning false lets the shell pop one level.

## Keyboard

Keyboard-first, no touch assumed. Bare `F / X / Z / C` are Up / Down / Left /
Right outside text-entry fields; the evdev mapping lives in
`platform::map_key_code` and is unit-tested.

LVGL 9.5 only moves group focus on `LV_KEY_NEXT` / `LV_KEY_PREV`. Everything
else arrives as `LV_EVENT_KEY` on the focused object, so `view::widgets::FocusList`
handles Up/Down itself. Use `FocusList` for every menu and settings list:
Enter activates (`LV_EVENT_CLICKED`, which covers both Enter and a pointer),
Left/Right call the adjust callback.

Short Esc goes back one level; long Esc exits the app. `PrintScreen` captures
the active screen; `Help` opens the key reference for the current screen.

## Modules

A module is one screen derived from `screen::ModuleScreen`. The base class
owns the honest states and both gates:

| State | Meaning |
| --- | --- |
| `Unavailable` | the capability was probed and is missing; the screen says which and what would provide it |
| `Confirming` | the module transmits and the operator has not yet confirmed authorization for this session |
| `Starting` | real setup in progress |
| `Running` | operating, with real data |
| `Failed` | setup or operation failed, with what failed and what to do |

A module implements `start_module()` (must end in `Running` or `Failed`),
`build_module(lv_obj_t*)` (the running UI) and optionally `stop_module()`.

Threading: LVGL is single-threaded. Background work reports back with
`lv_async_call()`; `set_state()` and every widget call happen on the UI thread.

### Registration

`src/app/module_catalog.cpp` is the single registry and is owned by the
integrator. A module ships a factory with a stable signature and the
integrator adds the catalog row:

```cpp
// module header
std::unique_ptr<screen::ModuleScreen> create_loot_module(screen::ModuleContext& context);
```

```cpp
// module_catalog.cpp (integrator)
model::ModuleDescriptor{"loot", "Loot", "Browse and export captures.",
                        platform::Capability::Filesystem, false, &create_loot_module};
```

Only implemented modules are listed. A roadmap item without code is absent,
because "coming soon" is not an honest state. `tests/test_registry.cpp`
fails if a descriptor has no factory, an empty field or a duplicate id.

## Capabilities

`platform::Capability` is the closed set of runtime facts. `probe_capability`
never transmits and never disturbs an attached module; its side effects are
confined to the app's own loot directory, which the `Filesystem` probe creates
and write-tests with a short-lived probe file. `platform::capability_monitor()`
caches results; the shell invalidates it when a category or module opens so
hotplug is picked up.

`wifi_inject` is available only after the explicit `aireplay-ng --test`
self-test wrote a marker bound to the dedicated radio's interface, PHY and
MAC (`iface=... phy=... mac=...`); a different adapter or swapped dongle
cannot inherit it, and a failed re-test clears the marker. `WifiMonitor` and
`WifiAp` probe only the dedicated (non-uplink) radio's PHY via
`/sys/class/net/<iface>/phy80211` + `iw phy <phy> info`; aggregate `iw list`
is not used for gating. `BleAdv`/`BleGatt` still require live verification;
`Serial`, `Gps`, `Nfc`, `Cc1101` and `Nrf24` probe real device/sysfs metadata
and report "detected but unverified" or "NO MODULE DETECTED" honestly. A probe
reports a capability only when it observed it, and a probe whose command
failed says so instead of blaming the hardware. Do not add a flag that forces
a capability on.

## Settings

`model::Settings` is the persisted state; `app::SettingsStore` loads, saves
and notifies. Screens change settings only through `SettingsStore::update`,
which validates by saving and reports the error. The shell applies settings
(dark mode, brightness, screen timeout, rotation) through a store listener.

## Verification

```sh
cmake --preset linux-x86-64 && cmake --build --preset linux-x86-64-dbg
ctest --preset linux-x86-64-dbg            # host unit tests
cmake --workflow --preset cp0-cross-package # AArch64 binary + dist/*.deb
SDL_VIDEODRIVER=dummy timeout 6 ./build/linux-x86-64/Debug/threatmatrix
```

Pure logic (parsers, models, math) gets a test in `tests/`. Anything that
needs the panel, the keypad or a radio is verified on the device and recorded
in `docs/DEVICE-NOTES.md`; the desktop build cannot prove it.

## What not to do

- No fake results, placeholder screens, or progress that is not real.
- No capability bypass, in any build.
- No resident databases or whole-capture buffers in RAM (~350 MB usable).
- No `EVIOCGRAB` on the shared evdev device.
- No new source convention: sources are globbed by directory; keep files in
  the directory their layer owns.
