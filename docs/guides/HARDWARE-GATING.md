# Hardware gating

The single biggest trust signal in a portable security tool is that it never
pretends. If a radio, driver, module or permission is missing, the screen says
so. This is the rule that separates this app from a demo.

## Principle

**Detect, never assume.** Capability detection runs once at startup and again
on hotplug. Every module screen reads the detected capability. A module that
cannot run shows an honest, labelled state — never a fake result, never a
spinner, never a silent empty list.

## Capability model

Each capability is a small, testable fact about the running system:

| Capability | How it is detected | Gates |
| --- | --- | --- |
| `wifi_monitor` | `iw dev` / `iw list` reports monitor mode; interface can be switched | WiFi Scanner, Packet Monitor, Probe Sniffer, Station Scanner, EAPOL, Wardriving, WiFi Guardian, IoT Recon |
| `wifi_inject` | Monitor interface **proven** to transmit injected frames | Beacon Spammer, Deauther, Auth Flood, Karma, Drone Deauth |
| `wifi_ap` | AP mode available; hostapd/dnsmasq present | Captive Portal, Karma |
| `ble_scan` | BlueZ adapter present and scanning | BLE Scanner, tracker scan/detect |
| `ble_adv` | LE advertising supported | BLE Beacon, BLE Spoofer, Phantom Flood, AirTag Replay |
| `ble_gatt` | GATT client operations succeed | WhisperPair, Airoha RACE, SkeletonKey, KARR, AirTag Scream |
| `nrf24` | SPI/USB NRF24 module responds to a probe | 2.4 GHz suite, 2.4GHz Watchdog |
| `cc1101` | SPI/USB CC1101 module responds | Sub-GHz suite, SubGHz Sentinel |
| `nfc` | PN532 / Chameleon Ultra / ST25R3916 present | RFID suite |
| `gps` | NMEA sentences arriving | Wardriving geotag |
| `touch` | Touch device in `/proc/bus/input/devices` | Touch Calibrate, touch mirroring |

Detection must be cheap and non-destructive: a probe that could not disturb an
attached module, and must not be run in a tight loop.

## States a module must implement

| State | Meaning |
| --- | --- |
| `unavailable` | Gate is false. Show which capability is missing and what hardware/driver would provide it. |
| `starting` | Real setup in progress (interface switching, service start). |
| `running` | Operating, with real data or real progress. |
| `failed` | Setup or operation failed: say what failed and what to do next. |

## Active modules

Anything that transmits has two gates, both required:

1. **Capability** — e.g. `wifi_inject` must be true.
2. **Authorization** — the per-session authorized-use confirmation from
   `docs/ETHICS.md`.

Neither gate may have a debug bypass in a release build.

## Wording

Match the upstream style for missing hardware (`NO MODULE DETECTED`) and extend
it with the reason:

- Good: `NO MODULE DETECTED — CC1101 not attached (SPI0 / USB-SPI)`.
- Good: `Monitor mode unavailable on wlan0 (driver: …)`.
- Bad: `Coming soon`, `Error`, an empty list with no explanation, or a
  progress bar that never reflects real progress.

## Testing the unavailable path

Every gated module must be exercised with its gate forced false on a device
that lacks the hardware, and with the hardware attached. A module that only
works on the developer's fully-equipped unit is not done.
