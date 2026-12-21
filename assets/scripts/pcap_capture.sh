#!/bin/sh
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
# Usage: pcap_capture.sh <name> <seconds> <tcpdump filter...>
NAME="${1:-capture}"
SECONDS="${2:-20}"
shift 2 2>/dev/null || true
U="${SUDO_USER:-$(id -un)}"
H="$(getent passwd "$U" | cut -d: -f6)"
D="${XDG_DATA_HOME:-$H/.local/share}/threatmatrix/loot"
mkdir -p "$D"
F="$D/pcap_${NAME}_$(date +%Y%m%d_%H%M%S).pcap"
export PATH="$PATH:/usr/local/sbin:/usr/sbin:/sbin"
if ! command -v tcpdump >/dev/null 2>&1; then
  echo "tcpdump not installed (System > Install tools)"
  exit 0
fi
echo "capturing $NAME for ${SECONDS}s -> $F"
if [ "$#" -gt 0 ]; then
  timeout "$SECONDS" tcpdump -i any -nn -U -w "$F" "$@" 2>&1
else
  timeout "$SECONDS" tcpdump -i any -nn -U -w "$F" 2>&1
fi
if [ -s "$F" ]; then
  echo "saved $F"
else
  echo "no packets captured"
fi
