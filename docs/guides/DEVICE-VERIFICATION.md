# Device verification runbook (M0)

Everything downstream depends on what this runbook finds. Do not commit scope
for active Wi-Fi modules before it is answered. Record the output in
`docs/DEVICE-NOTES.md` (create it if missing) with the date and the device's
kernel version.

## Reach the device

Resolve **by MAC**, never by a remembered IP: FogoPuter is
`f0:40:af:90:71:42`. The hub's `192.168.4.11` is a last-known hint only.

```sh
ip neigh | grep -i 'f0:40:af:90:71:42'
# or scan the LAN, then confirm the MAC before connecting
```

Use an SSH alias or an explicit identity when several devices are present, and
keep host-key verification on. Prefer the owner's user session for anything
touching `APPLaunch.service` — a root shell has a different HOME, D-Bus and
permission context.

## Read-only snapshot

Run the hub's snapshot script **on the device** (read-only, no sudo, no
secrets):

```sh
~/Work/cpz/tools/snapshot.sh
```

## The checks that decide scope

### 1. Wi-Fi chip, monitor mode, injection — the critical unknown

```sh
iw dev                                   # interfaces and modes
iw list | sed -n '/Supported interface modes/,/^$/p'
iw list | grep -i -A2 'monitor'
iw list | grep -i 'injection\|supported TX frame types' -A6
lspci 2>/dev/null | grep -i -E 'network|wireless' ; lsusb | grep -i -E 'wifi|wlan|realtek|ralink|mediatek'
dmesg | grep -i -E 'brcm|rtl|mt76|ath|mac80211' | head -20
```

Decide:

- **Monitor mode available** → passive modules (scanner, sniffers, EAPOL,
  wardriving, WiFi Guardian) are in scope.
- **Injection available** → active modules (beacon spam, deauth, auth flood,
  Karma, drone deauth) are possible on-board.
- **Neither** → degrade to what the driver allows and document a supported USB
  injection-capable dongle. Say it in the README; do not fake it.

Prove injection rather than trusting `iw list`: a monitor-mode interface that
claims injection support can still fail to transmit.

### 2. Bluetooth / BLE

```sh
bluetoothctl --version
hciconfig -a 2>/dev/null || bluetoothctl list
bluetoothctl show
bluetoothctl scan on   # then: scan off
```

Record: BlueZ version, adapter address, LE advertising support, GATT client
support.

### 3. Input: keyboard and touch

```sh
cat /proc/bus/input/devices
ls -l /dev/input/by-path/
dmesg | grep -i tca8418
```

Record the keypad event node and whether any touch controller exists. If there
is no touch device, the UI is keyboard-only and Touch Calibrate is omitted —
not stubbed.

### 4. Display

```sh
cat /proc/fb
ls -l /dev/fb*
```

Record which node is the 320×170 panel. On this unit the panel is
`panel-mipi-dbid`; select by matching `mipi`/`panel`/`lcd` and excluding
`hdmi`. Do not hard-code `/dev/fb0`.

### 5. Memory and storage

```sh
free -m
cat /proc/meminfo | head -5
df -h / /boot 2>/dev/null
```

Budget: 512 MB total, ~350 MB usable, and a process above ~120 MB RSS risks
swap thrash or the OOM killer. Measure the app's RSS while idle and while
scanning before adding resident state.

### 6. External-radio attachment paths

```sh
ls /dev/spidev* /dev/i2c-* /dev/ttyS* /dev/ttyUSB* 2>/dev/null
cat /proc/device-tree/model 2>/dev/null; ls /sys/class/gpio 2>/dev/null | head
```

Record which of SPI, I²C, UART and USB are usable for NRF24, CC1101, PN532 and
GPS. This decides Tier B feasibility and the wording of the "module required"
screens.

### 7. Kernel and image identity

```sh
uname -a
cat /etc/os-release
systemctl --user status APPLaunch.service --no-pager | head -20
```

## After the run

1. Write `docs/DEVICE-NOTES.md` with the raw findings and the scope decisions.
2. Update `docs/ROADMAP.md`: move items out of `blocked`, or record the
   degradation and the fallback hardware.
3. Only then start Epic 2 / Epic 4 work.
