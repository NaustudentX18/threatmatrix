# Packaging and installing

## Produce the package

```sh
cmake --workflow --preset cp0-cross-package
ls dist/threatmatrix_*_arm64.deb
```

Inspect before shipping:

```sh
dpkg-deb -I dist/threatmatrix_0.1.0_rev1_arm64.deb   # Package/Version/Architecture/Maintainer
dpkg-deb -c dist/threatmatrix_0.1.0_rev1_arm64.deb   # file list
```

## What the package installs

| Path | Source |
| --- | --- |
| `/usr/bin/threatmatrix` | `install(TARGETS ${PROJECT_NAME})` |
| `/etc/threatmatrix.conf` | `config/threatmatrix.conf` (listed in `conffiles`) |
| `/usr/share/threatmatrix/{audio,fonts,images}/` | `assets/` |
| `/usr/share/APPLaunch/applications/threatmatrix.desktop` | `cmake/templates/app.desktop.in` |
| `/usr/share/APPLaunch/share/images/threatmatrix*.png` | `assets/images/` |
| `/usr/share/doc/threatmatrix/` | `README.md`, third-party asset licence |

No systemd service is installed: `APP_INSTALL_SYSTEMD_SERVICE` is `OFF`. A
security tool must not autostart. If you ever enable it, disable
`APPLaunch.service` first: both write `/dev/fb0`, and two writers corrupt the
panel output and fight over input focus.

The Debian package name is the project slug (`threatmatrix`), set explicitly in
`cmake/cm0-package.cmake`. Do not let it be derived from the display name —
`Threat Matrix` slugifies to `threat-matrix`, which then mismatches
`app-builder.json` and the store's package identity.

## APPLaunch contract

The generated entry must stay valid:

```ini
[Desktop Entry]
Type=Application
Name=Threat Matrix
Comment=Wireless security audit toolkit for Cardputer Zero
Exec=/usr/bin/threatmatrix
Icon=share/images/threatmatrix.png
Terminal=false
Categories=Utility;
StartupNotify=false
```

Rules APPLaunch enforces:

- The section header must be exactly `[Desktop Entry]`.
- `Name` and `Exec` are required; entries missing either are skipped.
- An `Exec` value already registered by another entry is skipped.
- Relative `Icon` paths resolve under `/usr/share/APPLaunch`.
- `Terminal=false` runs the executable directly — **no arguments, no shell**.
  If arguments or environment setup are ever needed, add a wrapper script under
  `bin/` and point `Exec` at it.
- `Terminal=true` splits on whitespace with no quoting; it is for CLI apps only
  and is not the mode for this app.

## Install on the device

```sh
scp dist/threatmatrix_0.1.0_rev1_arm64.deb pi@<device>:~
ssh pi@<device> 'sudo apt install ./threatmatrix_0.1.0_rev1_arm64.deb'
ssh pi@<device> 'sudo systemctl restart APPLaunch.service'
```

`APPLaunch.service` is a **user** service on this device and it owns
`/dev/fb0`. Stop it before running any second framebuffer writer, and restart it
afterwards:

```sh
systemctl --user stop APPLaunch.service     # before a second writer
systemctl --user restart APPLaunch.service  # after install / to reload entries
```

## Acceptance checks on device

1. The entry appears in the launcher carousel **with the icon**.
2. Selecting it draws on the 320×170 panel, not on HDMI.
3. The keyboard drives the app; short Esc goes back one level, long Esc exits.
4. Returning to the launcher works, and the launcher still redraws correctly.
5. After a reboot the entry is still present and still launches.

## Store submission

Not part of this flow. `PUBLISH.md` tracks the store record; submission is only
done on explicit request. Note that `store.share_code` and the four 320×170
screenshots are still TODOs, and active wireless modules may be rejected in
store review.
