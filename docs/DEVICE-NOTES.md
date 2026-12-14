# DEVICE-NOTES — FogoPuter device truth (M0)

Probed live over SSH 2026-12-14 (~23:20 UTC). Device: **FogoPuter**, MAC `f0:40:af:90:71:42`,
Raspberry Pi **Compute Module 0 Rev 1.0+**, kernel `6.18.39+rpt-rpi-v8` (aarch64),
Debian 13 userland. Uptime 32 min at probe time, load 0.00. APPLaunch active.

This file is the M0 exit artifact: it decides Tier A scope and unblocks M3/M4.
Where this file and `~/.omp/agent/AGENTS.md` disagree, AGENTS.md wins.

## Wi-Fi

| Interface | Chip / driver | Bus | State at probe | Monitor mode |
| --- | --- | --- | --- | --- |
| `wlan0` | Broadcom brcmfmac (CYW4343x family), MAC `f0:40:af:90:71:42` | SDIO | UP, associated to "Dustys-NBN" ch11 (2462 MHz, 20 MHz) | **Supported** (`iw list` phy#0: IBSS, managed, AP, monitor, P2P-client, P2P-GO) |
| `wlan1` | Realtek RTL8812AU/8821AU (`0bda:0811`), driver `rtl8821au` | USB | DOWN | **Supported** (`iw phy` lists monitor) |

- On-board radio is `wlan0` and is the house uplink — **never** flip it to monitor mode
  casually; `~/bin/mon-on`/`mon-off` toggle `wlan1` only.
- **Injection is not yet live-verified** on either radio. `iw` confirms monitor-mode
  interface support; raw TX injection must be proven with a real frame test before any
  M4 active module ships (Beacon Spammer, Deauther, Auth Flood, Karma, Drone Deauth).
- `iw` 6.9 is installed on the device (`/usr/sbin/iw`; not on the non-login SSH PATH).

## Bluetooth / BLE

- BlueZ **5.82** (`bluetoothctl`), `btmgmt` works; `bluetoothctl show` over plain SSH
  timed out at probe time (dbus/session context), `btmgmt info` is the reliable probe.
- `hci0`: UART, **Murata Type-1YN (CYW4343A2)** combo, BD_ADDR `F0:40:AF:90:71:43`,
  currently **DOWN** (not powered).
- Supported settings include: `le`, `advertising`, `secure-conn`, `privacy`,
  `static-addr`, `phy-configuration`, `br/edr`, `ssp`, `bondable`, `connectable`.
- BLE scan (M3 BLE Scanner) and BLE advertising (M4 beacon/spoof/flood modules) are
  both capability-plausible on this controller; live verification happens with M3/M4.

## Touch

- **No touch controller.** The only input devices are: `vc4-hdmi` (HDMI CEC remote),
  `gpio_ir_recv` (on-board IR receiver, event2), `tca8418c` (**keyboard matrix scan
  controller**, I2C `1-0034`, event3 — EV=13, no ABS axes, PROP=0), `ES8389-Audio
  Headphones` (jack detect).
- Consequence: Touch Calibrate entry is **omitted, not faked**; touch mirroring does
  not exist. Keyboard is the only input path (M1 input work already targets it).

## Framebuffer / display

- One framebuffer: `/dev/fb0` = `panel-mipi-dbid` (320×170 panel). `/dev/fb_lcd` is a
  symlink to `fb0`. Do not follow hub text claiming otherwise; exclude `hdmi`.
- `pwrite` 108800 bytes per frame; `mmap` may not flush (host-side note, still true).

## GPIO / SPI / I2C header exposure

- SPI: `/dev/spidev0.1` present (bus 0, CS 1).
- I2C: `i2c-1`, `i2c-2`, `i2c-11` (bcm2835) plus mux channels `i2c-0`/`i2c-10`
  (`i2c-11-mux`). The tca8418c keyboard sits on `i2c-1` at 0x34.
- GPIO: gpiochip entries exposed under `/sys/class/gpio` (chip0–chip2 visible).
- Tier B attachment paths are therefore real options: **SPI header** (spidev0.1 +
  GPIO) and **USB** (a hub is present: Genesys `05e3:0610`, already carrying the
  wlan1 dongle and an ICS Advent USB 10/100 LAN).

## On-board IR (bonus finding)

- `gpio_ir_recv` at `/dev/input/event2` (IR receiver on the board). Epic 5's IR module
  can use this for receive without extra hardware; transmit still needs GPIO bit-bang
  or USB IR.

## RAM budget

- **446 MB total**, ~200 MB available at probe time, buff/cache 203 MB.
- zram swap 445 MB (99 MB used at probe), zstd, pinned via
  `/etc/systemd/zram-generator.conf`. `/var/swap` (446 MB file) is NOT active swap but
  must stay: `systemd-zram-setup@zram0.service` has `BindsTo=rpi-setup-loop@var-swap.service`.
- `gpu_mem` was lowered 128→32 in `/boot/firmware/config.txt` (MemTotal 353→446 MB).
- Target for Threat Matrix: stay under ~120 MB RSS with LVGL + BlueZ + hostapd resident.

## Audio

- ES8389 codec (`card1-SPI-1 connected`); ALSA userspace `libasound.so.2` soname
  matches BSP 1.2.14. Headphone jack detect present (event4).

## What M0 does NOT yet answer

1. **Packet injection** on `wlan0`/`wlan1` — needs a live TX test (M4 gate).
2. **BLE advertising stability** under load — needs a live M3/M4 test.
3. Fidelity of reconstructed v4.x modules — only ground truth is README + v4.0 bin
   strings until compared against real CYD hardware.

## Do-not list (device-specific, verified)

- Do not reinstall the toolchain, re-download the BSP, or re-clone LVGL.
- Do not replace `libasound.so.2.0.0`.
- Do not hardcode a panel named `st7789v` or avoid `/dev/fb0`.
- Do not leave `APPLaunch.service` running while a second process writes `/dev/fb0`
  (`systemctl --user stop APPLaunch.service`, test, then restart).
- Do not remember `192.168.4.11`; resolve by MAC `f0:40:af:90:71:42`.
- Do not delete `/var/swap` on the device (zram BindsTo dependency).