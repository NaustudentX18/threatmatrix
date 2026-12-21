#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""SPI transfer helper for /dev/spidevB.C using the Linux spidev ioctl."""
import argparse
import fcntl
import struct
import sys

SPI_IOC_WR_MODE = 0x40016B01
SPI_IOC_WR_BITS_PER_WORD = 0x40016B03
SPI_IOC_WR_MAX_SPEED_HZ = 0x40046B04
SPI_IOC_MESSAGE_1 = 0x40206B00


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bus", type=int, default=0)
    parser.add_argument("--device", type=int, default=1)
    parser.add_argument("--speed", type=int, default=1000000)
    parser.add_argument("--tx", default="0000", help="hex bytes to transmit")
    args = parser.parse_args()
    tx = bytes.fromhex(args.tx.replace(" ", ""))
    if not tx:
        print("spi_xfer: empty tx", file=sys.stderr)
        return 2
    path = f"/dev/spidev{args.bus}.{args.device}"
    try:
        fd = open(path, "r+b", buffering=0)
    except OSError as exc:
        print(f"spi_xfer: cannot open {path}: {exc}", file=sys.stderr)
        return 2
    try:
        fcntl.ioctl(fd, SPI_IOC_WR_MODE, struct.pack("B", 0))
        fcntl.ioctl(fd, SPI_IOC_WR_BITS_PER_WORD, struct.pack("B", 8))
        fcntl.ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, struct.pack("I", args.speed))
        buf = bytearray(tx)
        tx_addr = 0
        # struct spi_ioc_transfer (kernel 5.x+): 8 u64? use canonical 32-byte layout
        transfer = struct.pack("QIIIIIIII", 0, 0, len(tx), args.speed, 0, 8, 0, 0, 0)
        rx = bytearray(len(tx))
        tx_buf = (__import__("ctypes").c_ubyte * len(tx)).from_buffer(buf)
        rx_buf = (__import__("ctypes").c_ubyte * len(tx)).from_buffer(rx)
        # Rewrite struct with actual pointers for tx_buf/rx_buf.
        transfer = struct.pack("QIIIIIIII", __import__("ctypes").addressof(tx_buf), __import__("ctypes").addressof(rx_buf),
                               len(tx), args.speed, 0, 8, 0, 0, 0)
        fcntl.ioctl(fd, SPI_IOC_MESSAGE_1, transfer)
        print(f"tx: {args.tx}")
        print("rx: " + rx.hex())
    except OSError as exc:
        print(f"spi_xfer: ioctl failed: {exc}", file=sys.stderr)
        return 1
    finally:
        fd.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
