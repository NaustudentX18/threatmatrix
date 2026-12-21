---
name: Bug report
about: Report a failure or incorrect state in Threat Matrix
title: "[bug] "
labels: bug
---

## Device and build

- Device: Cardputer Zero / Zero Lite
- Installed package version (`dpkg-query -W threatmatrix`):
- Kernel (`uname -a`):
- Launcher/app: APPLaunch version / `systemctl --user status APPLaunch.service`

## What happened

- Screen / module opened:
- Expected result:
- Actual result / exact error text (copy from the log output or `journalctl --user -u APPLaunch`):

## Hardware / capability state

Paste the relevant Radio test row value (or `capabilities` detail) and whether the
module showed the honest "not available" state. Note attached USB/SPI/I2C/IR/BLE
hardware if relevant.

## Screenshots / loot

Attach a 320x170 framebuffer screenshot if possible (F12 inside the app). Do not
attach secrets, private keys, or unredacted personal network details.
