#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""Send LLMNR queries (multicast 224.0.0.252:5355) and print A/AAAA answers."""
import argparse
import random
import socket
import struct
import sys


def encode_name(name):
    out = b""
    for label in name.strip(".").split("."):
        if label:
            out += bytes([len(label)]) + label.encode("ascii", "ignore")
    return out + b"\x00"


def query_packet(name):
    tid = random.randint(0, 0xFFFF)
    header = struct.pack("!HHHHHH", tid, 0, 1, 0, 0, 0)
    return tid, header + encode_name(name) + struct.pack("!HH", 1, 1)


def skip_name(data, offset):
    while offset < len(data):
        length = data[offset]
        if length == 0:
            return offset + 1
        if length & 0xC0 == 0xC0:
            return offset + 2
        offset += 1 + length
    return offset


def parse_answers(data):
    if len(data) < 12:
        return []
    _, flags, qd, an, ns, ar = struct.unpack("!HHHHHH", data[:12])
    offset = 12
    for _ in range(qd):
        offset = skip_name(data, offset) + 4
    results = []
    for _ in range(an + ns + ar):
        if offset >= len(data):
            break
        offset = skip_name(data, offset)
        if offset + 10 > len(data):
            break
        rtype, rclass, ttl, rdlen = struct.unpack("!HHIH", data[offset:offset + 10])
        offset += 10
        rdata = data[offset:offset + rdlen]
        offset += rdlen
        if rtype == 1 and len(rdata) == 4:
            results.append(".".join(str(b) for b in rdata))
        elif rtype == 28 and len(rdata) == 16:
            results.append(":".join(f"{rdata[i] ^ 0:02x}{rdata[i + 1]:02x}" for i in range(0, 16, 2)))
    return results


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--names", default="wpad,gateway,router")
    parser.add_argument("--seconds", type=int, default=3)
    args = parser.parse_args()
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM, socket.IPPROTO_UDP)
    sock.setsockopt(socket.IPPROTO_IP, socket.IP_MULTICAST_TTL, 1)
    sock.settimeout(0.5)
    pending = {}
    for name in [n.strip() for n in args.names.split(",") if n.strip()]:
        tid, packet = query_packet(name)
        pending[tid] = name
        try:
            sock.sendto(packet, ("224.0.0.252", 5355))
        except OSError as exc:
            print(f"LLMNR error: {exc}", file=sys.stderr)
            return 1
    import time
    end = time.time() + args.seconds
    answered = 0
    while time.time() < end:
        try:
            data, addr = sock.recvfrom(2048)
        except socket.timeout:
            continue
        except OSError:
            break
        if len(data) < 12:
            continue
        tid, flags = struct.unpack("!HH", data[:4])
        name = pending.get(tid, "?")
        answers = parse_answers(data)
        if flags & 0x8000:
            answered += 1
            print(f"LLMNR response {addr[0]} {name} -> {', '.join(answers) if answers else 'no A/AAAA'}")
    if answered == 0:
        print("LLMNR: no responses (names: " + ", ".join(pending.values()) + ")")
    return 0


if __name__ == "__main__":
    sys.exit(main())
