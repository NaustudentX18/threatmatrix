#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""Receive and decode a NEC IR frame from /dev/lirc1 via ir-ctl --mode2.

Also supports --input FILE for a captured mode2 trace (tests/offline).
"""
import argparse
import subprocess
import sys


def parse_lines(lines):
    events = []
    for line in lines:
        line = line.strip()
        if not line:
            continue
        parts = line.split()
        try:
            if parts[0] in ("pulse", "space") and len(parts) >= 2:
                events.append((parts[0], int(float(parts[1]))))
            elif line[0] in "+-" and len(line) > 1:
                events.append(("pulse" if line[0] == "+" else "space", int(float(line[1:]))))
        except ValueError:
            continue
    return events


def decode_nec(events):
    i = 0
    while i + 1 < len(events):
        kind, duration = events[i]
        if kind == "pulse" and 8000 <= duration <= 10000 and events[i + 1][0] == "space" and 3800 <= events[i + 1][1] <= 5000:
            bits = []
            j = i + 2
            while j + 1 < len(events) and len(bits) < 32:
                space_kind, space = events[j]
                mark_kind, mark = events[j + 1]
                if space_kind != "space" or mark_kind != "pulse" or not (400 <= mark <= 800):
                    break
                if 300 <= space <= 800:
                    bits.append(0)
                elif 1300 <= space <= 1900:
                    bits.append(1)
                else:
                    break
                j += 2
            if len(bits) == 32:
                value = 0
                for bit in bits:
                    value = (value << 1) | bit
                bytes_ = [(value >> (8 * (3 - k))) & 0xff for k in range(4)]
                addr, naddr, cmd, ncmd = bytes_
                checks = "valid" if (addr ^ naddr) == 0xff and (cmd ^ ncmd) == 0xff else "checksum-mismatch"
                print(f"NEC bits={''.join(map(str, bits))}")
                print(f"NEC scancode=0x{value:08x} bytes={value:08x} address=0x{addr:02x} command=0x{cmd:02x} ({checks})")
                return 0
        i += 1
    return 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--device", default="/dev/lirc1")
    parser.add_argument("--timeout", type=int, default=8)
    parser.add_argument("--input")
    args = parser.parse_args()
    if args.input:
        lines = open(args.input, encoding="utf-8", errors="replace").read().splitlines()
    else:
        try:
            result = subprocess.run(
                ["ir-ctl", "-d", args.device, "-r", "-1", "--mode2"],
                stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, timeout=args.timeout)
        except Exception as exc:
            print(f"ir_decode: ir-ctl failed: {exc}", file=sys.stderr)
            return 2
        if result.returncode != 0 and not result.stdout.strip():
            print(f"ir_decode: receive failed: {result.stderr.strip()}", file=sys.stderr)
            return 2
        lines = result.stdout.splitlines()
    events = parse_lines(lines)
    if not events:
        print("ir_decode: no IR pulses captured")
        return 1
    if decode_nec(events) != 0:
        print(f"ir_decode: raw events captured ({len(events)}); protocol not recognised")
        for kind, duration in events[:40]:
            print(f"{kind} {duration}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
