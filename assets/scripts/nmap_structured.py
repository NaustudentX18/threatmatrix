#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""Structured nmap scan: runs nmap -oX -, parses XML, prints host/port lines and JSON."""
import argparse
import json
import os
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ET


def default_gateway():
    try:
        with open("/proc/net/route", encoding="utf-8") as handle:
            for line in handle.readlines()[1:]:
                parts = line.split()
                if len(parts) > 3 and parts[1] == "00000000":
                    ip = int(parts[2], 16)
                    return ".".join(str((ip >> shift) & 0xFF) for shift in (0, 8, 16, 24))
    except OSError:
        pass
    return ""


def parse_xml(xml_text):
    root = ET.fromstring(xml_text)
    hosts = []
    for host in root.findall("host"):
        status = host.find("status")
        if status is not None and status.attrib.get("state") != "up":
            continue
        addresses = [a.attrib.get("addr", "") for a in host.findall("address") if a.attrib.get("addrtype") in ("ipv4", "ipv6")]
        if not addresses:
            continue
        hostname = ""
        hn = host.find("hostnames/hostname")
        if hn is not None:
            hostname = hn.attrib.get("name", "")
        ports = []
        for port in host.findall("ports/port"):
            state = port.find("state")
            if state is None or state.attrib.get("state") != "open":
                continue
            service = port.find("service")
            ports.append({
                "port": int(port.attrib.get("portid", "0")),
                "protocol": port.attrib.get("protocol", "tcp"),
                "state": state.attrib.get("state", ""),
                "service": service.attrib.get("name", "") if service is not None else "",
                "product": service.attrib.get("product", "") if service is not None else "",
                "version": service.attrib.get("version", "") if service is not None else "",
            })
        hosts.append({"address": addresses[0], "hostname": hostname, "ports": ports})
    return {"hosts": hosts}


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--target", default="")
    parser.add_argument("--ports", default="--top-ports 100")
    parser.add_argument("--service", action="store_true")
    parser.add_argument("--json-out", default="")
    parser.add_argument("--timeout", type=int, default=45)
    args = parser.parse_args()
    if not shutil.which("nmap"):
        print("nmap not installed (System > Install tools)", file=sys.stderr)
        return 1
    target = args.target or default_gateway() or "127.0.0.1"
    argv = ["nmap", "-Pn", "-T4", "-n", "-oX", "-"]
    if args.service:
        argv.append("-sV")
    argv.extend(args.ports.split())
    argv.append(target)
    try:
        result = subprocess.run(argv, capture_output=True, text=True, timeout=args.timeout, check=False)
    except subprocess.TimeoutExpired:
        print(f"nmap timed out after {args.timeout}s", file=sys.stderr)
        return 1
    xml_text = result.stdout
    try:
        report = parse_xml(xml_text)
    except ET.ParseError as exc:
        print(f"nmap XML parse failed: {exc}", file=sys.stderr)
        print(result.stderr, file=sys.stderr)
        return 1
    report["target"] = target
    for host in report["hosts"]:
        print(f"NMAP host {host['address']} {host['hostname'] or ''}".rstrip())
        for port in host["ports"]:
            svc = " ".join(x for x in (port["service"], port["product"], port["version"]) if x)
            print(f"NMAP port {host['address']} {port['port']}/{port['protocol']} {port['state']} {svc}".rstrip())
    if not report["hosts"]:
        print(f"nmap: no hosts reported for {target}")
    print("NMAP_JSON " + json.dumps(report, separators=(",", ":")))
    if args.json_out:
        os.makedirs(os.path.dirname(args.json_out) or ".", exist_ok=True)
        with open(args.json_out, "w", encoding="utf-8") as handle:
            json.dump(report, handle, indent=2)
        print(f"NMAP json {args.json_out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
