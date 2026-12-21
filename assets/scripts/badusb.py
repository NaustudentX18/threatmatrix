#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""DuckyScript subset runner for /dev/hidg0 (USB HID keyboard gadget)."""
import argparse
import sys
import time

MOD_SHIFT = 0x02
MOD_CTRL = 0x01
MOD_ALT = 0x04
MOD_GUI = 0x08

KEYS = {
    "ENTER": 0x28, "ESC": 0x29, "BACKSPACE": 0x2A, "TAB": 0x2B, "SPACE": 0x2C,
    "CAPSLOCK": 0x39, "DELETE": 0x4C, "UP": 0x52, "DOWN": 0x51, "LEFT": 0x50, "RIGHT": 0x4F,
    "HOME": 0x4A, "END": 0x4D,
}
LETTERS = {
    "a": 0x04, "b": 0x05, "c": 0x06, "d": 0x07, "e": 0x08, "f": 0x09, "g": 0x0A,
    "h": 0x0B, "i": 0x0C, "j": 0x0D, "k": 0x0E, "l": 0x0F, "m": 0x10, "n": 0x11,
    "o": 0x12, "p": 0x13, "q": 0x14, "r": 0x15, "s": 0x16, "t": 0x17, "u": 0x18,
    "v": 0x19, "w": 0x1A, "x": 0x1B, "y": 0x1C, "z": 0x1D,
    "1": 0x1E, "2": 0x1F, "3": 0x20, "4": 0x21, "5": 0x22, "6": 0x23, "7": 0x24,
    "8": 0x25, "9": 0x26, "0": 0x27, "-": 0x2D, "=": 0x2E, "[": 0x2F, "]": 0x30,
    ";": 0x33, "'": 0x34, "`": 0x35, "\\": 0x31, ",": 0x36, ".": 0x37, "/": 0x38,
}
SHIFT_CHARS = {"!": "1", "@": "2", "#": "3", "$": "4", "%": "5", "^": "6", "&": "7",
               "*": "8", "(": "9", ")": "0", "_": "-", "+": "=", "{": "[", "}": "]",
               ":": ";", '"': "'", "~": "`", "|": "\\", "<": ",", ">": ".", "?": "/"}


def send(fd, modifier, keycode):
    fd.write(bytes([modifier, 0, keycode, 0, 0, 0, 0, 0]))
    fd.flush()
    time.sleep(0.01)
    fd.write(bytes(8))
    fd.flush()
    time.sleep(0.01)


def type_char(fd, ch):
    if ch in LETTERS:
        code = LETTERS[ch]
        shift = MOD_SHIFT if (ch.isalpha() and ch.isupper()) else 0
        if ch.isupper():
            code = LETTERS[ch.lower()]
        send(fd, shift, code)
    elif ch in SHIFT_CHARS:
        send(fd, MOD_SHIFT, LETTERS[SHIFT_CHARS[ch]])
    elif ch.isupper() and ch.lower() in LETTERS:
        send(fd, MOD_SHIFT, LETTERS[ch.lower()])
    else:
        send(fd, 0, 0)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--script", help="DuckyScript file")
    parser.add_argument("--demo", action="store_true", help="type a harmless demo string")
    args = parser.parse_args()
    try:
        fd = open("/dev/hidg0", "wb", buffering=0)
    except OSError as exc:
        print(f"badusb: cannot open /dev/hidg0: {exc}", file=sys.stderr)
        return 2
    try:
        if args.demo:
            for ch in "echo threatmatrix":
                type_char(fd, ch)
            send(fd, 0, KEYS["ENTER"])
            return 0
        if not args.script:
            print("badusb: --script FILE or --demo required", file=sys.stderr)
            return 2
        with open(args.script, encoding="utf-8", errors="replace") as handle:
            for raw in handle:
                line = raw.rstrip("\n")
                stripped = line.strip()
                if not stripped or stripped.startswith("REM") or stripped.startswith("//"):
                    continue
                upper = stripped.upper()
                if upper.startswith("DELAY "):
                    time.sleep(float(stripped.split(maxsplit=1)[1]) / 1000.0)
                elif upper.startswith("STRING "):
                    for ch in stripped[7:]:
                        type_char(fd, ch)
                elif upper in KEYS:
                    send(fd, 0, KEYS[upper])
                elif upper.startswith("ENTER"):
                    send(fd, 0, KEYS["ENTER"])
                elif upper.startswith("GUI "):
                    key = upper.split(maxsplit=1)[1].lower()
                    send(fd, MOD_GUI, LETTERS.get(key, 0))
                elif upper.startswith("CTRL "):
                    key = upper.split(maxsplit=1)[1].lower()
                    send(fd, MOD_CTRL, LETTERS.get(key, 0))
                else:
                    for ch in line:
                        type_char(fd, ch)
    finally:
        fd.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
