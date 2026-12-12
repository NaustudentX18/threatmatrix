# Threat Matrix

Portable wireless security auditing for **M5Stack Cardputer Zero** — a
keyboard-driven 320×170 LVGL toolkit that reimplements the HaleHound-CYD audit
suite on the Linux radio stack (nl80211/mac80211, BlueZ) instead of ESP32.

> **Status: pre-alpha scaffold.** The application shell builds and packages, but
> **no radio module is implemented yet**. There is no release and no `.deb` in
> the wild. See [docs/ROADMAP.md](docs/ROADMAP.md) for what is planned and
> [docs/FIRST-RUN.md](docs/FIRST-RUN.md) for the build-push checklist that ends
> at the first real launch on hardware.

| | |
| --- | --- |
| Display name | Threat Matrix |
| Package / binary / repo slug | `threatmatrix` |
| Version | `0.1.0` |
| Target | Cardputer Zero / Zero Lite (CM0, AArch64, 512 MB RAM, 320×170 ST7789v3, 46-key keyboard) |
| UI | LVGL 9.5, framebuffer + evdev on device, SDL on desktop |
| License | MIT — see [LICENSE](LICENSE) and [NOTICE](NOTICE) |

## What exists today

- LVGL + CMake application scaffold derived from the CardputerZero Template,
  renamed to Threat Matrix and building for desktop (SDL) and device
  (AArch64 cross, Debian package).
- BSP-sysroot toolchain fix so the cross build compiles against the device's
  own glibc/libstdc++ headers instead of the host's.
- Brand assets, packaging metadata, and the documentation set in `docs/`.

## What does not exist yet

- Any Wi-Fi, Bluetooth/BLE, sub-GHz, RFID, jam-detection or SIGINT module.
- The hierarchical menu, theme, and keyboard navigation described in the plan.
- Spectrum/waterfall visualisation.
- Device verification of Wi-Fi monitor mode and packet injection — the single
  biggest unknown, because it decides whether active modules are possible on
  the on-board radio at all.

## Build

Desktop (SDL) preview:

```sh
cmake --preset linux-x86-64
cmake --build --preset linux-x86-64-dbg
./build/linux-x86-64/Debug/threatmatrix
```

Device cross build + Debian package (AArch64):

```sh
cmake --workflow --preset cp0-cross-package
# artifact: dist/threatmatrix_0.1.0_rev1_arm64.deb
```

Full detail, including the host prerequisites and the BSP sysroot, is in
[docs/guides/BUILD.md](docs/guides/BUILD.md).

## Install on a device

```sh
scp dist/threatmatrix_0.1.0_rev1_arm64.deb pi@<device>:~
ssh pi@<device> 'sudo apt install ./threatmatrix_0.1.0_rev1_arm64.deb && sudo systemctl restart APPLaunch.service'
```

Installed layout:

| Path | Purpose |
| --- | --- |
| `/usr/bin/threatmatrix` | Application executable |
| `/etc/threatmatrix.conf` | System-default settings (startup theme) |
| `/usr/share/threatmatrix/` | Runtime assets: fonts, images, audio |
| `/usr/share/APPLaunch/applications/threatmatrix.desktop` | APPLaunch launcher entry |
| `/usr/share/APPLaunch/share/images/threatmatrix*.png` | Launcher icons |
| `/usr/share/doc/threatmatrix/` | README and third-party asset licence notes |

See [docs/guides/PACKAGE-AND-INSTALL.md](docs/guides/PACKAGE-AND-INSTALL.md).

## Documentation

| Doc | Contents |
| --- | --- |
| [docs/ROADMAP.md](docs/ROADMAP.md) | Every module, tiered, with hardware gates, dependencies, effort and acceptance criteria |
| [docs/FIRST-RUN.md](docs/FIRST-RUN.md) | Ordered build-push checklist to the first working launch on hardware |
| [docs/PLAN.md](docs/PLAN.md) | Original implementation plan and design decisions |
| [docs/ETHICS.md](docs/ETHICS.md) | Authorized-use policy and gating rules for active modules |
| [docs/guides/BUILD.md](docs/guides/BUILD.md) | Host and cross builds, presets, toolchain notes |
| [docs/guides/PACKAGE-AND-INSTALL.md](docs/guides/PACKAGE-AND-INSTALL.md) | `.deb`, APPLaunch registration, device install |
| [docs/guides/DEVICE-VERIFICATION.md](docs/guides/DEVICE-VERIFICATION.md) | Runbook for the blocking hardware-capability checks |
| [docs/guides/ADDING-A-MODULE.md](docs/guides/ADDING-A-MODULE.md) | Module contract: model/viewmodel/view, gating, honest states |
| [docs/guides/INPUT-AND-NAVIGATION.md](docs/guides/INPUT-AND-NAVIGATION.md) | Keyboard matrix, evdev codes, navigation and Esc rules |
| [docs/guides/HARDWARE-GATING.md](docs/guides/HARDWARE-GATING.md) | Capability detection and the "module required" state |
| [docs/guides/TROUBLESHOOTING.md](docs/guides/TROUBLESHOOTING.md) | Framebuffer, input, launcher, packaging failures |
| [PUBLISH.md](PUBLISH.md) | Application Store record (not submitted) |

## Attribution

Threat Matrix is a Cardputer Zero port of **HaleHound-CYD** © 2026 Jesse C.
Hale, which derives from **ESP32-DIV** © 2023 CiferTech; both MIT. The
application scaffold comes from the CardputerZero Template © 2026 M5Stack
Technology CO LTD. No upstream source has been copied — see [NOTICE](NOTICE).

## Authorized use

Audit only networks and systems you own or are authorized to test. Active
modules are gated behind detected hardware capability and an explicit
confirmation. See [docs/ETHICS.md](docs/ETHICS.md).
