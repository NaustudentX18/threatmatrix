#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""Threat Matrix authenticated WebUI / remote console.

Off by default: the app starts this helper only when the operator opens the
WebUI screen. Requires the per-session token read from stdin (never argv).
Serves status, logs, loot download, live 320x170 framebuffer snapshot and an
optional virtual keypad through /dev/uinput.
"""
import argparse
import base64
import fcntl
import hmac
import html
import json
import os
import struct
import subprocess
import sys
import threading
import time
import urllib.parse
import zlib
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

WIDTH, HEIGHT = 320, 170
FB_BYTES = WIDTH * HEIGHT * 2

KEYS = {
    "ESC": 1, "ENTER": 28, "BACKSPACE": 14, "SPACE": 57, "SYSRQ": 99,
    "F": 33, "X": 45, "Z": 44, "C": 46,
    "A": 30, "B": 48, "D": 32, "E": 18, "G": 34, "H": 35, "I": 23, "J": 36,
    "K": 37, "L": 38, "M": 50, "N": 49, "O": 24, "P": 25, "Q": 16, "R": 19,
    "S": 31, "T": 20, "U": 22, "V": 47, "W": 17, "Y": 21,
    "0": 11, "1": 2, "2": 3, "3": 4, "4": 5, "5": 6, "6": 7, "7": 8, "8": 9, "9": 10,
    "MINUS": 12, "DOT": 52, "SLASH": 53,
}

UI_DEV_CREATE = 0x5501
UI_DEV_DESTROY = 0x5502
UI_SET_EVBIT = 0x40045564
UI_SET_KEYBIT = 0x40045565
UI_DEV_SETUP = 0x405c5503


class VirtualKeypad:
    def __init__(self):
        self.fd = -1
        self.lock = threading.Lock()
        try:
            fd = os.open("/dev/uinput", os.O_WRONLY | os.O_NONBLOCK)
            fcntl.ioctl(fd, UI_SET_EVBIT, 0)
            fcntl.ioctl(fd, UI_SET_EVBIT, 1)
            for code in set(KEYS.values()):
                fcntl.ioctl(fd, UI_SET_KEYBIT, code)
            name = b"tm-webui-kbd"
            setup = struct.pack("HHHH80sI", 0x03, 0x1234, 0x5679, 1, name, 0)
            fcntl.ioctl(fd, UI_DEV_SETUP, setup)
            fcntl.ioctl(fd, UI_DEV_CREATE)
            self.fd = fd
        except Exception:
            self.fd = -1

    def available(self):
        return self.fd >= 0

    def send(self, key_name):
        code = KEYS.get(key_name.upper())
        if code is None or self.fd < 0:
            return False
        with self.lock:
            now = time.time()
            for value in (1, 0):
                ts = int(now)
                us = int((now % 1) * 1e6)
                os.write(self.fd, struct.pack("llHHi", ts, us, 1, code, value))
                os.write(self.fd, struct.pack("llHHi", ts, us, 0, 0, 0))
                if value == 1:
                    time.sleep(0.05)
        return True

    def close(self):
        if self.fd >= 0:
            try:
                fcntl.ioctl(self.fd, UI_DEV_DESTROY)
            except Exception:
                pass
            os.close(self.fd)
            self.fd = -1


def png_chunk(tag, payload):
    return (struct.pack(">I", len(payload)) + tag + payload +
            struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF))


def framebuffer_png():
    with open("/dev/fb0", "rb") as handle:
        raw = handle.read(FB_BYTES)
    if len(raw) < FB_BYTES:
        raise RuntimeError("short framebuffer read")
    rgb = bytearray()
    for y in range(HEIGHT):
        rgb.append(0)
        row = raw[y * WIDTH * 2:(y + 1) * WIDTH * 2]
        line = bytearray(WIDTH * 3)
        for x in range(WIDTH):
            value = row[x * 2] | (row[x * 2 + 1] << 8)
            line[x * 3] = ((value >> 11) & 0x1f) * 255 // 31
            line[x * 3 + 1] = ((value >> 5) & 0x3f) * 255 // 63
            line[x * 3 + 2] = (value & 0x1f) * 255 // 31
        rgb.extend(line)
    header = struct.pack(">IIBBBBB", WIDTH, HEIGHT, 8, 2, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + png_chunk(b"IHDR", header) +
            png_chunk(b"IDAT", zlib.compress(bytes(rgb), 6)) + png_chunk(b"IEND", b""))


def run_cmd(args, timeout=3):
    try:
        return subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                              text=True, timeout=timeout).stdout
    except Exception as exc:
        return str(exc)


def status_payload(state):
    mem = {}
    try:
        for line in Path("/proc/meminfo").read_text().splitlines()[:5]:
            key, value = line.split(":", 1)
            mem[key] = value.strip()
    except Exception:
        pass
    wifi = run_cmd(["sh", "-c", "PATH=$PATH:/usr/sbin:/sbin iw dev 2>&1 | grep -E 'Interface|type|ssid' || true"])
    jobs = []
    try:
        for path in sorted(Path(state["loot"]).rglob("*")):
            if path.is_file():
                jobs.append({"path": str(path.relative_to(state["loot"])), "bytes": path.stat().st_size})
    except Exception:
        pass
    return {
        "app": "Threat Matrix",
        "time": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "uptime": Path("/proc/uptime").read_text().split()[0] if Path("/proc/uptime").exists() else "",
        "memory": mem,
        "wifi": wifi,
        "loot": state["loot"],
        "files": jobs[:200],
        "keypad": state["keypad"].available(),
    }


def make_handler(state):
    token = state["token"]

    def authorized(handler):
        header = handler.headers.get("Authorization", "")
        if header.startswith("Basic "):
            try:
                decoded = base64.b64decode(header[6:]).decode("utf-8", "replace")
                _, password = decoded.split(":", 1)
                if hmac.compare_digest(password, token):
                    return True
            except Exception:
                pass
        cookie = handler.headers.get("Cookie", "")
        for part in cookie.split(";"):
            if part.strip().startswith("tm_token="):
                if hmac.compare_digest(part.strip().split("=", 1)[1], token):
                    return True
        return False

    class Handler(BaseHTTPRequestHandler):
        def log_message(self, fmt, *args):
            return

        def _send(self, status, body, content_type="text/plain; charset=utf-8", headers=None):
            if isinstance(body, str):
                body = body.encode("utf-8")
            self.send_response(status)
            self.send_header("Content-Type", content_type)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            if headers:
                for key, value in headers.items():
                    self.send_header(key, value)
            self.end_headers()
            try:
                self.wfile.write(body)
            except OSError:
                pass

        def _handle(self):
            parsed = urllib.parse.urlparse(self.path)
            query = urllib.parse.parse_qs(parsed.query)
            if parsed.path == "/" and query.get("token") and hmac.compare_digest(query["token"][0], token):
                self._send(200, "<html><body>Authenticated. <a href='/api/status'>status</a></body></html>",
                           "text/html; charset=utf-8",
                           {"Set-Cookie": f"tm_token={token}; HttpOnly; SameSite=Strict; Path=/"})
                return
            if not authorized(self):
                self._send(401, "authentication required", headers={"WWW-Authenticate": 'Basic realm="Threat Matrix"'})
                return

            if parsed.path in ("/", "/index.html"):
                files = status_payload(state)["files"]
                rows = "".join(
                    f"<li><a href='/loot/{html.escape(item['path'])}'>{html.escape(item['path'])}</a> "
                    f"({item['bytes']} B)</li>" for item in files[:80])
                page = (
                    "<!doctype html><meta name='viewport' content='width=device-width,initial-scale=1'>"
                    "<title>Threat Matrix WebUI</title><style>body{font-family:sans-serif;background:#130133;color:#f4eeff;padding:16px}"
                    "a{color:#7df9ff}button{padding:6px 10px;margin:2px;border-radius:6px;border:1px solid #3d2270;background:#1b0a3f;color:#f4eeff}"
                    "img{image-rendering:pixelated;width:320px;height:170px;border:1px solid #3d2270}</style>"
                    "<h1>Threat Matrix WebUI</h1><p>Authenticated remote console.</p>"
                    "<p><a href='/api/status'>JSON status</a> | <a href='/api/logs'>logs</a> | "
                    "<a href='/api/loot'>loot JSON</a> | <a href='/api/screen.png'>live screen</a></p>"
                    "<img src='/api/screen.png' alt='device screen'>"
                    "<p>Keypad: ESC ENTER F X Z C</p><div id='keys'></div>"
                    "<p>Loot files:</p><ul>" + (rows or "<li>(empty)</li>") + "</ul>"
                    "<script>const ks=['ESC','ENTER','F','X','Z','C','BACKSPACE'];"
                    "for(const k of ks){let b=document.createElement('button');b.textContent=k;"
                    "b.onclick=()=>fetch('/api/keypad?key='+k,{method:'POST'});keys.appendChild(b);}</script>")
                self._send(200, page, "text/html; charset=utf-8")
            elif parsed.path == "/api/status":
                self._send(200, json.dumps(status_payload(state)), "application/json")
            elif parsed.path == "/api/logs":
                logs = run_cmd(["sh", "-c", "export PATH=$PATH:/usr/sbin:/sbin; journalctl -n 60 --no-pager 2>&1 || dmesg | tail -60"])
                self._send(200, logs, "text/plain; charset=utf-8")
            elif parsed.path == "/api/loot":
                self._send(200, json.dumps(status_payload(state)["files"]), "application/json")
            elif parsed.path == "/api/screen.png":
                try:
                    data = framebuffer_png()
                    self._send(200, data, "image/png")
                except Exception as exc:
                    self._send(503, f"screen unavailable: {exc}")
            elif parsed.path in ("/api/keypad", "/api/key") and self.command == "POST":
                key = (query.get("key") or [""])[0]
                ok = state["keypad"].send(key)
                self._send(200 if ok else 400, json.dumps({"ok": ok, "key": key}), "application/json")
            elif parsed.path.startswith("/loot/"):
                rel = urllib.parse.unquote(parsed.path[len("/loot/"):])
                root = Path(state["loot"]).resolve()
                target = (root / rel).resolve()
                if root not in target.parents and target != root:
                    self._send(403, "forbidden")
                    return
                if not target.is_file():
                    self._send(404, "not found")
                    return
                data = target.read_bytes()
                self._send(200, data, "application/octet-stream",
                           {"Content-Disposition": f'attachment; filename="{target.name}"'})
            else:
                self._send(404, "not found")

        def do_GET(self):
            self._handle()

        def do_POST(self):
            self._handle()

    return Handler


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--loot", required=True)
    parser.add_argument("--port", type=int, default=8080)
    parser.add_argument("--bind", default="0.0.0.0")
    args = parser.parse_args()

    token = sys.stdin.readline().strip()
    if len(token) < 6:
        print("webui: missing session token on stdin", file=sys.stderr)
        return 1
    os.makedirs(args.loot, exist_ok=True)
    keypad = VirtualKeypad()
    state = {"loot": args.loot, "token": token, "keypad": keypad}
    server = ThreadingHTTPServer((args.bind, args.port), make_handler(state))
    print(f"WEBUI READY http://{args.bind}:{args.port} keypad={'yes' if keypad.available() else 'no'}")
    sys.stdout.flush()
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
        keypad.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
