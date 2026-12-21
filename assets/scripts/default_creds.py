#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""Gateway admin probe: common login paths, HTTP Basic default-credential test, reference list."""
import argparse
import base64
import sys
import urllib.error
import urllib.request

PAIRS = [
    ("admin", "admin"), ("admin", "password"), ("admin", "1234"),
    ("root", "root"), ("root", "admin"), ("user", "user"), ("guest", "guest"),
]
PATHS = ["/", "/login", "/admin", "/cgi-bin/luci"]


def default_gateway():
    try:
        with open("/proc/net/route", encoding="utf-8") as handle:
            for line in handle.readlines()[1:]:
                p = line.split()
                if len(p) > 3 and p[1] == "00000000":
                    ip = int(p[2], 16)
                    return ".".join(str((ip >> s) & 0xFF) for s in (0, 8, 16, 24))
    except OSError:
        pass
    return ""


def request(url, headers=None, timeout=4):
    req = urllib.request.Request(url, headers=headers or {})
    try:
        with urllib.request.urlopen(req, timeout=timeout) as resp:
            return resp.status, dict(resp.headers), resp.read(2048).decode("utf-8", "replace")
    except urllib.error.HTTPError as exc:
        return exc.code, dict(exc.headers), exc.read(2048).decode("utf-8", "replace")
    except Exception as exc:
        return 0, {}, str(exc)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--host", default="")
    parser.add_argument("--attempt", action="store_true")
    args = parser.parse_args()
    host = args.host or default_gateway()
    if not host:
        print("No default gateway; connect to a network first.")
        return 1
    base = f"http://{host}"
    print(f"Gateway {host}: probing {', '.join(PATHS)}")
    basic_paths = []
    for path in PATHS:
        status, headers, body = request(base + path)
        server = headers.get("Server", "")
        auth = headers.get("WWW-Authenticate", "")
        print(f"  {path} -> {status or 'unreachable'} {server} {auth}".rstrip())
        if status == 401 and "basic" in auth.lower():
            basic_paths.append(path)
        if "<form" in body.lower() or "password" in body.lower():
            print(f"    login form detected on {path}")
    if args.attempt and basic_paths:
        print("Testing HTTP Basic default credentials (authorized testing only):")
        for path in basic_paths:
            for user, password in PAIRS:
                token = base64.b64encode(f"{user}:{password}".encode()).decode()
                status, _, _ = request(base + path, {"Authorization": "Basic " + token})
                print(f"  {path} {user}:{password} -> {status or 'error'}")
                if status == 200:
                    print(f"  MATCH {user}:{password} on {path}")
                    break
    elif args.attempt:
        print("No HTTP Basic protected endpoint; form login cannot be tested safely. Reference candidates:")
    print("Default credential reference (change on first boot): admin/admin, admin/password, root/root, user/user, guest/guest.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
