#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""SSDP/UPnP discovery via M-SEARCH multicast; prints LOCATION/SERVER/USN."""
import argparse
import socket
import sys


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--seconds", type=int, default=4)
    args = parser.parse_args()
    message = (
        "M-SEARCH * HTTP/1.1\r\n"
        "HOST: 239.255.255.250:1900\r\n"
        'MAN: "ssdp:discover"\r\n'
        "MX: 2\r\n"
        "ST: ssdp:all\r\n\r\n"
    ).encode()
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP)
    sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_TTL, 2)
    sock.settimeout(args.seconds)
    try:
        sock.sendto(message, ("239.255.255.250", 1900))
    except OSError as exc:
        print(f"SSDP error: {exc}", file=sys.stderr)
        return 1
    seen = set()
    count = 0
    while True:
        try:
            data, addr = sock.recvfrom(4096)
        except socket.timeout:
            break
        except OSError:
            break
        text = data.decode("utf-8", "replace")
        headers = {}
        for line in text.splitlines()[1:]:
            if ":" in line:
                key, value = line.split(":", 1)
                headers[key.strip().lower()] = value.strip()
        key = (headers.get("location", ""), headers.get("server", ""), headers.get("usn", ""))
        if key in seen:
            continue
        seen.add(key)
        count += 1
        print(f"SSDP {addr[0]} server={headers.get('server', '')} usn={headers.get('usn', '')}")
        if headers.get("location"):
            print(f"  location={headers['location']}")
        if headers.get("st"):
            print(f"  st={headers['st']}")
    if count == 0:
        print("SSDP: no responses (multicast blocked or no UPnP devices)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
