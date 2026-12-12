# Troubleshooting

## The app does not appear in APPLaunch

1. The file must end in `.desktop` and live in
   `/usr/share/APPLaunch/applications/`.
2. The section header must be exactly `[Desktop Entry]`.
3. `Name` and `Exec` must be non-empty — entries missing either are skipped.
4. A duplicate `Exec` value is skipped. If another entry already uses
   `/usr/bin/threatmatrix`, the new one will not register.
5. `Icon` must resolve: relative paths resolve under `/usr/share/APPLaunch`, so
   `share/images/threatmatrix.png` means
   `/usr/share/APPLaunch/share/images/threatmatrix.png`.
6. Reload and watch the log:

```sh
sudo systemctl restart APPLaunch.service
sudo journalctl -u APPLaunch.service -f
```

## It appears but will not launch

- `Terminal=false` runs the executable directly: no arguments, no shell. If you
  need arguments, environment or a working directory, use a wrapper script
  under `bin/` and point `Exec` at it.
- Check the executable bit: `chmod 755 /usr/bin/threatmatrix`.
- Check the architecture: `file /usr/bin/threatmatrix` must say AArch64.
- Check dynamic libraries on the device: `ldd /usr/bin/threatmatrix`.

## Wrong display / black screen / drawing on HDMI

- The panel is not necessarily `/dev/fb0`. Check `cat /proc/fb` and select the
  node whose name matches `mipi`/`panel`/`lcd`, excluding `hdmi`.
- `APP_FRAMEBUFFER_DEVICE` currently defaults to `/dev/fb0`; pass the correct
  node explicitly until detection lands (ROADMAP Epic 0).
- Only one writer at a time. `APPLaunch.service` holds the framebuffer: stop it
  before running a second writer, restart it afterwards.

## Keyboard does nothing, or keys repeat oddly

- Confirm the device node:
  `/dev/input/by-path/platform-3f804000.i2c-event`, or find it via
  `cat /proc/bus/input/devices` (look for `tca8418`).
- `SYN_DROPPED` handling: discard until the next `SYN_REPORT` and clear stale
  modifiers.
- Do not hold an exclusive `EVIOCGRAB`; APPLaunch shares the device.
- Long-press Esc needs press/release tracking or a timer — key repeat alone is
  not enough.
- Symbol codes: `92` is `/`, `80` is `:`, `71` is `-`. Older tables are wrong.

## CJK text renders as square boxes

Montserrat and other Latin-only LVGL fonts have no CJK glyphs. Enable a
CJK-capable font (built-in Source Han Sans SC, or a runtime font via
`lv_tiny_ttf_create_file()`), package it, and verify on the **framebuffer**
build — SDL font fallback hides the problem on desktop.

## Text is clipped at 320×170

The panel is 320×170. Use full-screen root objects, disable unintended
scrolling, and keep typography compact: Montserrat 10 for body and lists, 12 for
numeric emphasis, 14 for titles only. Verify on the device, not in the
simulator.

## The launcher does not recover after the app exits

The app must release the framebuffer and the evdev device and handle `SIGINT`
(APPLaunch sends it on a long Home press, then `SIGKILL`). If the launcher is
stuck, restart `APPLaunch.service`.

## Build failures

- Mixing glibc versions (`<cmath>` from the host, `bits/mathcalls.h` from the
  sysroot): the `-nostdinc` block in
  `cmake/toolchains/cp0-aarch64-linux-gnu.cmake` must be present, and the flags
  must be in the cache — `CMAKE_<LANG>_FLAGS_INIT` alone only seeds the first
  configure.
- `arm_neon.h` errors: LVGL NEON draw ASM must stay off on this host (BSP GCC 14
  headers vs host GCC 16).
- Do not point `CMAKE_SYSROOT` at `/usr/aarch64-linux-gnu`; use the BSP sysroot
  at `~/.local/share/cpz/sdk`.

## Package name mismatch

`dpkg-deb -I` must show `Package: threatmatrix`. If it shows `threat-matrix`,
something re-derived the name from the display name; `cmake/cm0-package.cmake`
sets `CPACK_DEBIAN_PACKAGE_NAME` to `${PROJECT_NAME}` on purpose.

## Memory pressure

512 MB total, ~350 MB usable; a process above ~120 MB RSS risks swap thrash or
the OOM killer. Stream captures to disk, cap chart point counts, and measure RSS
while scanning before adding resident state.
