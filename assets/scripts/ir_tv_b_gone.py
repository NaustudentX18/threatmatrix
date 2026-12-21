#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""Send a small TV-B-Gone style power-code sweep on /dev/lirc0."""
import argparse
import subprocess
import sys
import time

# Common TV power scancodes across protocols supported by the kernel RC core.
CODES = [
    ("nec", "0x20df10ef", "LG"),
    ("samsung", "0xe0e040bf", "Samsung"),
    ("sony12", "0xa90", "Sony"),
    ("rc5", "0xc", "Philips RC5"),
    ("panasonic", "0x4004", "Panasonic"),
]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--device", default="/dev/lirc0")
    parser.add_argument("--delay", type=float, default=0.15)
    args = parser.parse_args()
    failures = 0
    for protocol, scancode, label in CODES:
        print(f"sending {label} power ({protocol}:{scancode}) ...", flush=True)
        result = subprocess.run(["ir-ctl", "-d", args.device, "-S", f"{protocol}:{scancode}"],
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if result.returncode != 0:
            failures += 1
            print(f"  failed: {result.stdout.strip() or 'ir-ctl error'}")
        time.sleep(args.delay)
    return 0 if failures < len(CODES) else 1


if __name__ == "__main__":
    sys.exit(main())
