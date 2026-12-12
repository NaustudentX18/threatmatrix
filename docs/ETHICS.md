# Authorized use policy

Threat Matrix is a security auditing tool. It contains, or will contain,
capabilities that can disrupt or impersonate wireless networks and devices.
Use it only where you have permission.

## Rules

1. **Only test systems you own, or systems you have explicit written
   authorization to test.** "It's in range" is not authorization.
2. **Active modules stay gated.** Anything that transmits — deauthentication,
   beacon spam, authentication flood, Karma/rogue AP, BLE spoofing, RFID
   emulation, sub-GHz replay — must be unreachable unless (a) the hardware
   capability is detected at runtime and (b) the operator has confirmed the
   authorized-use prompt for that session.
3. **No fake results.** If a radio, driver, module or permission is missing,
   the screen says so. A module never reports success it did not achieve.
4. **No silent capture of third-party traffic.** Captures and loot are written
   to the local filesystem only; nothing is uploaded anywhere.
5. **Respect radio regulations.** Transmitting on licensed or restricted
   spectrum, or at power levels above local limits, is the operator's legal
   responsibility. The app ships regulatory information screens, not legal
   advice.

## Operator-facing surfaces

- First-run notice: shown once, acknowledged with an explicit key press.
- Per-session confirmation before any active module runs.
- About → Regulatory: device e-label / FCC ID information for the hardware.
- About → Attribution: upstream MIT notices (see `NOTICE`).

## For contributors

A pull request that adds a transmitting capability must also add:

- the capability gate (hardware detection + confirmation),
- the honest "not available" state,
- an entry in `docs/ROADMAP.md` marking it as active/gated,
- nothing that weakens the gate (no "force enable" flag, no debug bypass that
  ships in release builds).

## Reporting misuse

This project does not police its users. If you find a build being used to
attack networks without authorization, report it to the network operator or
the relevant national CERT — not to this repository.
