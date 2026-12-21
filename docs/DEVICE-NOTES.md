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

## 2026-12-15 — full-build + M2 device verification

Installed package: `dist/threatmatrix_0.1.0_rev1_arm64.deb`, `/usr/bin/threatmatrix`
sha256 `87ddf8fec517cba7d4c9a8bec025ed95d36d45d9ce57c45129e49f0d5b179b83`.
Driven on the real panel with a throwaway uinput virtual keyboard
(`/dev/uinput`, created as root, discovered by the app's evdev scan) while
`APPLaunch.service` was stopped; APPLaunch was restarted afterwards and is
active. No physical keys were pressed by a human.

| Check | Result | Evidence |
| --- | --- | --- |
| Launch on panel, titlebar Wi-Fi/battery/clock | PASS — `/dev/fb0` (`panel-mipi-dbid`), Wi-Fi icon, battery %, clock visible | `docs/evidence/2026-12-15/verify_root.png` |
| Signal Matrix (M2) | PASS — live RSSI `-31…-35 dBm Dustys-NBN` from `iw dev wlan0 link`, RSSI chart line, spectrum trace, scrolling waterfall; synthetic RF feed labelled `SYNTHETIC RF` | `docs/evidence/2026-12-15/verify_matrix.png` |
| Searchable menu filter | PASS — typing `scan` narrows Wi-Fi to `Scan networks`, filter text visible, ESC clears | `docs/evidence/2026-12-15/verify_filter.png` |
| Data-driven tool catalog + ProcessRunner | PASS — `Interface info` (`iw dev`) streamed real output on device; gate shows `ready` | `docs/evidence/2026-12-15/verify_tool.png` |
| User script discovery | PASS — executable dropped in `~/.local/share/threatmatrix/scripts/` produced a `User scripts` category on next launch (test script removed after) | `docs/evidence/2026-12-15/verify_scripts.png` |
| Interactive terminal + sudo escalation | PASS — typed `sudo id`, output `uid=0(root) gid=0(root) groups=0(root)` | `docs/evidence/2026-12-15/verify_terminal.png` |
| Back navigation | PASS — matrix ESC → Signal category → root, focus restored | `docs/evidence/2026-12-15/esc1.png`, `esc2.png` |
| 10-minute RSS soak (Signal Matrix) | PASS — VmRSS 11076 → 11076 kB, range 10868–11116 kB (≈±250 kB noise, no growth) | 40 samples/15 s, 2026-12-15 12:40–12:50 UTC (M2 widgets build; final build differs only in idle-sleep + filter UI, re-checked VmRSS 10.2 MB) |
| Render CPU (Signal Matrix) | PASS — 33 ticks / 10 s = 3.3% and 28 ticks / 5 s = 5.6% of one core at 150 ms feed (~6.7 fps); idle root 8 ticks / 10 s = 0.8% | `/proc/<pid>/stat` utime+stime |

Device-only bugs found and fixed during this pass:

- `iw` lives in `/usr/sbin`, which the APPLaunch user-service PATH omits →
  capability probe said "iw not installed" and catalog tools failed. Added
  `platform::find_executable` (`src/platform/executable.*`, PATH + sbin
  fallback) used by `binary_exists`, capability probes and `ProcessRunner`.
- User scripts were scanned from `""` instead of `platform::user_scripts_dir()`.
- `lv_delay_ms()` in the shell's main loop busy-spun (98.5% CPU even idle);
  registered a sleeping `lv_delay_set_cb` in `app.cpp` (idle 0.8%).
- Category list covered the filter textarea (typed filter invisible) and the
  textarea padding clipped its single-line text; both fixed.
- Canvas widgets did not assign `core_obj_` (root() was null → LVGL assert);
  fixed, and direct canvas writes flush the draw-buf cache.
## 2026-12-15 — gap sweep: structured modules, root tools, loot (device verified)

Installed package: `dist/threatmatrix_0.1.0_rev1_arm64.deb`, `/usr/bin/threatmatrix`
sha256 `9e964201847eb020d4cd4e11ad4c2d893ab2bb01e42bdae910a2ff8ea21ffe05`.
Host tests: **84 pass, 0 fail**. APPLaunch stopped during direct runs, restarted
and active afterwards; test loot removed; wlan1 restored to managed.

| Check | Result | Evidence |
| --- | --- | --- |
| Wi-Fi AP scanner (`iw dev wlan1 scan`, root) | PASS — 19–21 APs parsed into structured list (SSID/hidden, channel, dBm, security/WPS), detail on Enter, CSV + JSONL in loot (0600) | `docs/evidence/2026-12-15/verify_wifi_scan.png` |
| Wi-Fi Monitor workspace (airodump-ng, root) | PASS — airmon-ng monitor VIF on wlan1, live parsed AP + client list (e.g. 12 APs / 4 clients), saves `-01.cap` + `-01.csv` to loot; ESC stops airodump and restores wlan1 to managed | `docs/evidence/2026-12-15/verify_wifi_monitor.png` |
| BLE Scanner (btmgmt, root) | PASS — rfkill unblock + hciconfig up + btmgmt power/le on + 8s `btmgmt find`; parsed devices with address/RSSI/type, CSV + JSONL in loot | `docs/evidence/2026-12-15/verify_ble_scan.png` |
| Host scan (nmap `-sn` root + per-host `-Pn -F -T4`) | PASS — 11 hosts on 192.168.4.0/22 with MAC/vendor; Enter on host streamed fast port scan (found 990/3000/6000 on .29); saved to loot | `verify_host_scan.png`, `verify_host_port.png` |
| Loot browser | PASS — lists loot files with sizes, Enter previews CSV/text (capped), ESC returns | `verify_loot.png`, `verify_loot_preview.png` |
| Root catalog tool (I2C scan) | PASS — `sudo -n -- i2cdetect -y 1` via ProcessRunner as_root; output streamed | `verify_i2c.png` |
| IR tools | PASS — `ir-ctl --features` shows lirc0 send + lirc1 receive | session capture |
| Module catalog | PASS — Wi-Fi, Bluetooth, Network, Signal, Hardware I/O (13), System (4), Loot, Settings, About, Terminal all registered; unique ids/fields tested | `verify_root.png` (older root) |

**Monitor-mode incident (important):** creating a monitor VIF on `wlan1` while the
interface is DOWN with `iw dev wlan1 interface add tmmon type monitor` deadlocked the
rtl8821au driver in the kernel (rtnl mutex stuck, every `ip`/`sudo` blocked; device
ended up stuck mid-shutdown until a physical power cycle). Creating monitor mode
through the app/airmon-ng **after** `ip link set wlan1 up` as root works reliably and
restores to managed on stop. Never add a monitor VIF while wlan1 is down.

**Recovery path when wedged:** `busctl call org.freedesktop.login1 /org/freedesktop/login1 org.freedesktop.login1.Manager Reboot b true`
initiates shutdown, but hung tasks can block it; physical power switch is the only
guaranteed recovery. `sudo pkill -f <pattern>` can match the remote shell's own command
line — kill by PID/inspect first.

Still not implemented from `docs/GAP-ANALYSIS.md`: active Wi-Fi/BLE attacks (deauth,
beacon/auth flood, Evil Portal credential capture, Karma, BLE spam/spoof/HID), injection
verification, probe/station sniffers, per-channel packet monitor, WiFi Guardian/jam
detect, GATT enum, GPS/CC1101/NFC/RFID/LoRa suites, BadUSB/USB gadget, WebUI/Web KVM, PIN
lock/stealth, i18n, reporting/automation, packet-filter capture presets.

## 2026-12-15 — live sniffer verification and focus/input fixes
- Live tcpdump-based passive screens confirmed on FogoPuter:
  - Packet monitor: 297 frames in 7 s across hopped channels 1,2,5,6,7,8,9,10,11,12,13 (chars/type counters parsed from radiotap lines). Evidence: docs/evidence/2026-12-15/verify_packet_monitor.png
  - Probe sniffer: captured a real probe request (Telstra354..., 2 probes, -86 dBm) with channel hopping; CSV loot saved. Evidence: verify_probe_sniffer.png
  - WiFi Guardian: tcpdump deauth/disassoc filter running, clean stop restores wlan1 managed. Evidence: verify_wifi_guardian.png
- Fixed fresh-root focus: FocusList::add_row no longer removes/re-adds all rows (those FOCUSED events corrupted selected_, making root open on Settings and filtered lists misselect). Root now opens on Wi-Fi row 0.
- Fixed ESC tracking when a previous key's release was lost: an ESC press can replace a stale tracked key so back/exit contract remains usable.
- Shared model::parse_tcpdump_80211_line parser + unit tests cover beacon/data/control/probe/deauth lines (89 tests pass).
- Final package installed: sha256 /usr/bin/threatmatrix = 52ae8893029de933da4f66c9dac7ae23da34ff1f0c0fcad5a9f2815b10f32f91; APPLaunch.service active, wlan1 managed, no leftover tcpdump/airmon state.

## 2026-12-15 — dual-band monitor + Controls scripts
- Dedicated adapter is USB Realtek 8812AU/8821AU (`0bda:0811`), supported bands 2.4 and 5 GHz (phy1). `iw phy phy1 info` frequencies parsed at runtime; disabled channels skipped; radar channels accepted by rtl8821au (tested 5180, 5260, 5500, 5745, 5825 MHz + frame capture on 5180).
- `platform::channel_hop_script()` now interleaves all supported 2.4/5/6 GHz channels; live Packet monitor showed `2.4+5 GHz` and captured both 2.4 (ch 1–12) and 5 GHz (ch 36–64) in 7 s. Evidence: `docs/evidence/2026-12-15/verify_dualband_packet_monitor.png`.
- Wi-Fi Monitor runs `airodump-ng --band abg` and labels capture band summary; Probe/Guardian/Packet screens show band summary in status.
- New `Controls` category backed by installed `assets/scripts/radio-ctl.sh`:
  - All radios ON/OFF, Wi-Fi adapter ON/OFF/reset, Monitor ON/OFF, Uplink ON/OFF, Wi-Fi rfkill ON/OFF, Bluetooth ON/OFF, cleanup jobs, radios status.
  - Tested live via SSH: wifi-adapter-off/on, monitor-on/off (wlan1 restore managed), bt-off/on (rfkill state verified), status; UI `Radios status` verified with screenshot. `all-off`/`uplink-off` intentionally not run over SSH (would drop the management link); syntax checked with `sh -n`.
- Host tests: 90/90 pass. Installed package sha256: `25a73abeb39b07d33955771b60ef9e8a6d9b3bd9e883bb920151422ff60ae52b`; APPLaunch.service active; wlan1 managed.
