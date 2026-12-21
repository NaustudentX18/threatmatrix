#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""Kismet integration: status or bounded capture on the dedicated Wi-Fi radio."""
import argparse
import shutil
import subprocess
import sys


def default_route_iface():
    try:
        with open("/proc/net/route", encoding="utf-8") as handle:
            for line in handle.readlines()[1:]:
                p = line.split()
                if len(p) > 1 and p[1] == "00000000":
                    return p[0]
    except OSError:
        pass
    return ""


def pick_iface():
    upload = default_route_iface()
    result = subprocess.run(["iw", "dev"], capture_output=True, text=True, check=False)
    for line in result.stdout.splitlines():
        line = line.strip()
        if line.startswith("Interface "):
            name = line.split()[1]
            if name != upload:
                return name
    return ""


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--seconds", type=int, default=20)
    args = parser.parse_args()
    if not shutil.which("kismet"):
        print("kismet not installed (apt install kismet)")
        return 0
    iface = pick_iface()
    if not iface:
        print("No dedicated (non-uplink) Wi-Fi radio for Kismet; attach a second adapter.")
        return 0
    print(f"Kismet capture on {iface} for {args.seconds}s ...")
    argv = ["timeout", str(args.seconds), "kismet", "-c", iface, "--no-ncurses-wrapper"]
    result = subprocess.run(argv, capture_output=True, text=True, check=False, timeout=args.seconds + 10)
    output = (result.stdout + result.stderr).strip()
    if output:
        print(output[-2000:])
    print(f"Kismet exited ({result.returncode})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
