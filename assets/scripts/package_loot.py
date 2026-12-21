#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""Package the loot tree into a ZIP with a SHA256SUMS manifest member."""
import argparse
import hashlib
import os
import sys
import zipfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--loot", required=True)
    parser.add_argument("--out", required=True)
    args = parser.parse_args()
    root = Path(args.loot).resolve()
    out = Path(args.out)
    if not root.is_dir():
        print("package_loot: loot directory missing", file=sys.stderr)
        return 1
    files = []
    for path in sorted(root.rglob("*")):
        if not path.is_file() or path.resolve() == out.resolve():
            continue
        name = path.name
        if ".tmp." in name:
            continue
        files.append(path)
    entries = []
    sums = []
    for path in files:
        rel = path.relative_to(root).as_posix()
        data = path.read_bytes()
        entries.append((rel, data))
        sums.append(f"{hashlib.sha256(data).hexdigest()}  {rel}")
    sums_data = ("\n".join(sums) + "\n").encode("utf-8")
    out.parent.mkdir(parents=True, exist_ok=True)
    tmp = out.with_name(out.name + ".tmp")
    with zipfile.ZipFile(tmp, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for rel, data in entries:
            archive.writestr(rel, data)
        archive.writestr("SHA256SUMS", sums_data)
    os.chmod(tmp, 0o600)
    os.replace(tmp, out)
    print(out)
    return 0


if __name__ == "__main__":
    sys.exit(main())
