# Building Threat Matrix

Two targets matter: a **desktop SDL build** for fast UI iteration, and the
**AArch64 cross build** that produces the device package. Both use the
repository's CMake presets — do not invent custom build directories.

## Presets

| Kind | Names |
| --- | --- |
| Configure | `linux-x86-64`, `darwin-arm64`, `darwin-x86-64`, `win32-msvc`, `win32-mingw64`, `cp0-cross`, `cp0-native` |
| Build | `<configure>-dbg`, `<configure>-rel` (e.g. `cp0-cross-rel`) |
| Workflow | `cp0-cross-package` = configure `cp0-cross` → build `cp0-cross-rel` → package `cp0-cross-deb` |

## Desktop (SDL)

```sh
cmake --preset linux-x86-64
cmake --build --preset linux-x86-64-dbg
./build/linux-x86-64/Debug/threatmatrix
```

The desktop build renders the same 320×170 layout in an SDL window and is the
right place to iterate on screens, navigation and typography. It cannot prove
anything about radios, framebuffer selection, or CJK glyph coverage on the
panel — those need the device.

## Device cross build

```sh
cmake --workflow --preset cp0-cross-package
# -> dist/threatmatrix_<version>_rev1_arm64.deb
```

The shared Cardputer Zero toolchain wrapper `cpz-cmake` (from the `cpz` hub)
configures and builds with the shared BSP and ccache; use it when you want the
hub's known-good sysroot and cache rather than a fresh FetchContent pull.

### Toolchain notes that matter on this host

- **BSP sysroot**: `~/.local/share/cpz/sdk` (the device's own Debian rootfs).
  Do not point `CMAKE_SYSROOT` at `/usr/aarch64-linux-gnu` — its glibc headers
  do not match the device.
- **`-nostdinc` fix**: `cmake/toolchains/cp0-aarch64-linux-gnu.cmake` drops the
  host compiler's libc/libstdc++ headers and forces the sysroot's own GCC and
  libstdc++ include dirs. Without it a translation unit mixes two glibc
  versions (`<cmath>` from the host, `bits/mathcalls.h` from the sysroot) and
  fails to compile. The flags are forced into the cache as well as
  `CMAKE_<LANG>_FLAGS_INIT`, because `_INIT` only seeds the first configure.
- **LVGL NEON draw ASM stays off.** The BSP's `arm_neon.h` is GCC 14; the host
  cross compiler is GCC 16 and cannot compile it. Do not enable
  `LV_USE_DRAW_SW_ASM_NEON` / `CONFIG_V9_5_LV_DRAW_SW_ASM_NEON` on this host.

## Framebuffer and input

The device build resolves the panel at startup: `LV_LINUX_FBDEV_DEVICE` wins,
then `/proc/fb` is scanned for `mipi`/`panel`/`lcd` (excluding `hdmi`), and
`APP_FRAMEBUFFER_DEVICE` is only the last-resort fallback. On FogoPuter this
selects `/dev/fb0` (`panel-mipi-dbid`). You can still override at configure
time with `-DAPP_FRAMEBUFFER_DEVICE=/dev/fbN`.

`APP_KEY_INPUT_DEVICE` overrides the evdev keyboard path; the default is the
TCA8418 keypad node (`/dev/input/by-path/platform-3f804000.i2c-event`).

## Tests

```sh
ctest --preset linux-x86-64-dbg --output-on-failure
```

The cross build needs the shared CM0 BSP sysroot (`CM0_SDK_ROOT`, normally
`~/.local/share/cpz/sdk` via `cpz-cmake`); hosted CI runs format + desktop
build + host tests, while the AArch64 package is produced locally with the BSP.

## Useful options

| Option | Default | Purpose |
| --- | --- | --- |
| `USE_DESKTOP` | `ON` | Build the SDL emulator target; `OFF` for CM0 |
| `APP_NAME` | `${PROJECT_NAME}` | Installed asset lookup name |
| `APP_CONFIG_FILE` | platform default | `config/threatmatrix.conf` on desktop, `/etc/threatmatrix.conf` on device |
| `APP_ASSETS_ROOT` | empty | Runtime assets root (expects `fonts/`, `images/`, `audio/`) |
| `CM0_ALLOW_FETCH_DEPS` | `ON` | Allow downloading missing CM0 BSP dependencies |

## Before you call a build good

```sh
file build/cp0-cross/Release/threatmatrix      # must be AArch64
git clang-format --diff HEAD~1 -- .            # CI checks changed lines only
```
