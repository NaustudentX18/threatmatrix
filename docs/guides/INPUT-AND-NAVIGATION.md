# Input and navigation

The Cardputer Zero has a 46-key keyboard driven by a TCA8418 I²C controller
(`0x34` on I2C1, interrupt on GPIO27) through the
`tca8418_keypad_m5stack` kernel driver. There is no confirmed touch controller;
the UI is keyboard-first.

## Device path

```
/dev/input/by-path/platform-3f804000.i2c-event
```

Apps that need text and codepoints should reuse the `keyboard_input.c` queue
pattern (key code, state, symbol name, UTF-8, codepoint) with the keymap at
`/usr/share/keymaps/tca8418_keypad_m5stack_keymap.map`. Simple apps can use
`lv_evdev_create(LV_INDEV_TYPE_KEYPAD, <path>)`.

APPLaunch shares the evdev device with child applications. Do **not** take an
exclusive `EVIOCGRAB` unless release on exit is guaranteed.

## Layers

- **Shift** — uppercase and shifted punctuation.
- **Fn** — orange layer: arrows, function keys, media, brightness/volume.
- **Sym** — blue symbol layer.

Modifiers work as hold, sticky (tap once), and lock (tap twice).

## Navigation keys (Fn layer)

| Keys | Action | Event |
| --- | --- | --- |
| Fn + F | Up | `KEY_UP` |
| Fn + X | Down | `KEY_DOWN` |
| Fn + Z | Left | `KEY_LEFT` |
| Fn + C | Right | `KEY_RIGHT` |
| Fn + K | Home | `KEY_HOME` |
| Fn + N | End | `KEY_END` |
| Fn + L / Fn + M | Page Up / Page Down | `KEY_PAGEUP` / `KEY_PAGEDOWN` |
| Fn + Backspace | Delete | `KEY_DELETE` |
| Long Esc | Exit app to APPLaunch | APPLaunch sends `SIGINT`, then `SIGKILL` |

**Outside text-entry fields, bind bare `F / X / Z / C` to Up / Down / Left /
Right.** Holding Fn through a whole menu is an ergonomic failure; menus and
lists must be drivable one-handed.

## Esc contract

- **Short press:** go back one level — previous screen, or close the current
  modal. Never exit the app on a short press.
- **Long press:** exit the app cleanly.

The short action runs on release, so a long press never also pops a screen or
closes a modal on its way out.

One deliberate exception to "never exit on a short press": the first-run
authorized-use notice treats a short `Esc` as refusing the notice, which quits
the app. Declining consent is not a navigation action.

Long-press detection must work without key repeat: track press and release
events, or use an LVGL timer. Handle `SIGINT` as a clean-exit path too, since
APPLaunch sends it on a long Home press.

## Symbol event codes

The driver emits these Linux event codes for the symbol layer:

| Code | Symbol | Code | Symbol | Code | Symbol | Code | Symbol |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 26 | `!` | 27 | `@` | 39 | `#` | 40 | `$` |
| 41 | `%` | 43 | `^` | 51 | `&` | 52 | `*` |
| 53 | `(` | 94 | `)` | 55 | `~` | 69 | `` ` `` |
| 70 | `_` | 71 | `-` | 72 | `+` | 73 | `=` |
| 74 | `[` | 75 | `]` | 76 | `{` | 77 | `}` |
| 79 | `;` | 80 | `:` | 81 | `'` | 82 | `"` |
| 83 | `<` | 85 | `>` | 86 | `\` | 89 | `\|` |
| 90 | `,` | 91 | `.` | 92 | `/` | 93 | `?` |

Do not use older reverse-engineered tables: code `92` is `/` (not `:`), `80` is
`:` (not `-`), `71` is `-` (not `:`).

## Stream handling

- On `SYN_DROPPED`, discard events until the next `SYN_REPORT`, clear stale
  modifier state, and resynchronise.
- Text-heavy screens must not assume a key repeat rate.
- Verify on the device: SDL/desktop builds cannot prove keypad behaviour.
