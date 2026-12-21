# Contributing to Threat Matrix

Threat Matrix is an LVGL 9.5 C++17 toolkit for M5Stack Cardputer Zero (320×170,
keyboard-only). Contributions must keep the capability gates and authorized-use
rules intact: never add a fake result, a hardcoded "available" state, or an
active module without a real hardware gate and per-session confirmation.

## Before you code

- Read `docs/guides/SHELL-CONTRACT.md`, `docs/guides/ADDING-A-MODULE.md`,
  `docs/guides/HARDWARE-GATING.md` and `docs/ETHICS.md`.
- Check the module catalog (`src/app/catalog/*.cpp`) for an existing tool
  before adding a new one. One module = one row; helpers live in
  `assets/scripts/` and are installed under `/usr/share/threatmatrix/scripts/`.
- Keep UI text in English source strings and add translations in
  `src/app/i18n.cpp` when user-facing. Technical module names may stay English.

## Build and test

```sh
cmake --preset linux-x86-64
cmake --build --preset linux-x86-64-dbg
ctest --preset linux-x86-64-dbg --output-on-failure
```

Device cross build + `.deb` (needs the Cardputer Zero BSP sysroot; see
`docs/guides/BUILD.md`):

```sh
cmake --workflow --preset cp0-cross-package
```

## Conventions

- **Process execution:** use `platform::ProcessRunner` (argv-only, streaming
  output, `stopped` cleanup). Never `system()` + shell interpolation with user
  input. Root commands go through `ProcessRunner`'s `as_root` (`sudo -n --`).
- **Python helpers:** stdlib only, `#!/usr/bin/env python3`, SPDX header, no
  network downloads without an explicit tool purpose, print clear errors to
  stderr and exit non-zero on failure.
- **Capabilities:** add a `platform::Capability` case in
  `src/platform/capabilities.{h,cpp}` with a real probe, label and requirement.
  A capability gate must never report available from a version check alone if
  the device can lack the radio/daemon (see BLE advertising probe).
- **Lists and keys:** keep 320×170 layout, short row values, `ESC` back and
  `HOLD ESC` exit; add help text in `help_content()`.
- **Tests:** pure parsers/helpers get deterministic tests under `tests/`
  (`CHECK`/`CHECK_EQ` from `test_support.h`). Never test that a source string
  exists or that a function merely does not throw.
- **Formatting:** `clang-format` (the repo `.clang-format`); CI checks changed
  lines only. Python helpers and shell scripts must pass
  `python3 -m py_compile` / `sh -n`.

## Reporting bugs / requesting features

Use the GitHub issue templates under `.github/ISSUE_TEMPLATE/`: include the
device image, kernel, exact screen/module, observed vs expected output, and
whether the module reported its honest unavailable state. Do not attach secrets
or private keys; redact MAC addresses/SSIDs if needed.

## Security and authorized use

Threat Matrix is for auditing systems you own or are authorized to test.
Active transmitters (Wi-Fi injection/deauth, Evil Portal, BLE advertising, IR
send, BadUSB, hardware writes) must remain gated. Report security issues
privately through the repository's security contact rather than a public issue.
