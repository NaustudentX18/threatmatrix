#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""Structured BLE scan for Threat Matrix via BlueZ D-Bus.

Starts LE discovery on a BlueZ adapter, waits for the requested window and
prints one TM_BLE JSON line per device, including a reconstructed AD-structure
hex blob (name + service data + manufacturer data) that the C++ advert decoder
parses for iBeacon/Eddystone/AirTag/Fast Pair/Swift Pair detection.
"""
import argparse
import json
import sys
import time

import dbus


def add_ad(structure, ad_type, payload):
    if len(payload) > 252:
        return
    structure.append(len(payload) + 1)
    structure.append(ad_type & 0xff)
    structure.extend(payload)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--adapter", default="")
    parser.add_argument("--seconds", type=int, default=12)
    args = parser.parse_args()

    bus = dbus.SystemBus()
    manager = dbus.Interface(bus.get_object("org.bluez", "/"),
                             "org.freedesktop.DBus.ObjectManager")
    objects = manager.GetManagedObjects()
    adapter_path = None
    for path, interfaces in objects.items():
        if "org.bluez.Adapter1" not in interfaces:
            continue
        if args.adapter and args.adapter in path:
            adapter_path = path
            break
        if adapter_path is None:
            adapter_path = path
    if adapter_path is None:
        print("ble_scan: no BlueZ adapter found", file=sys.stderr)
        return 1

    adapter = dbus.Interface(bus.get_object("org.bluez", adapter_path),
                             "org.bluez.Adapter1")
    try:
        properties = dbus.Interface(bus.get_object("org.bluez", adapter_path),
                                    "org.freedesktop.DBus.Properties")
        properties.Set("org.bluez.Adapter1", "Powered", dbus.Boolean(True))
    except Exception:
        pass
    try:
        adapter.SetDiscoveryFilter({"Transport": dbus.String("le")})
    except Exception:
        pass
    try:
        adapter.StartDiscovery()
    except Exception as error:
        print("ble_scan: StartDiscovery failed: %s" % error, file=sys.stderr)
        return 1

    try:
        time.sleep(max(1, args.seconds))
        objects = manager.GetManagedObjects()
        for path, interfaces in objects.items():
            device = interfaces.get("org.bluez.Device1")
            if not device:
                continue
            address = str(device.get("Address", ""))
            if not address:
                continue
            name = str(device.get("Alias", "") or device.get("Name", "") or "")
            rssi_value = device.get("RSSI")
            rssi = int(rssi_value) if rssi_value is not None else 0
            address_type = str(device.get("AddressType", "") or "")
            if address_type.lower() == "public":
                type_label = "LE Public"
            elif address_type.lower() == "random":
                type_label = "LE Random"
            elif device.get("Class"):
                type_label = "BR/EDR Public"
            else:
                type_label = address_type

            ad = bytearray()
            if name:
                add_ad(ad, 0x09, name.encode("utf-8", "replace")[:248])
            for uuid, data in (device.get("ServiceData") or {}).items():
                try:
                    payload = bytes(bytearray(int(value) for value in data))
                except Exception:
                    continue
                text = str(uuid).lower()
                if text.endswith("-0000-1000-8000-00805f9b34fb"):
                    short = int(text[:8], 16)
                    if short < 0x10000:
                        add_ad(ad, 0x16,
                               bytes([short & 0xff, (short >> 8) & 0xff]) + payload)
                        continue
                raw = text.replace("-", "")
                if len(raw) == 32:
                    try:
                        add_ad(ad, 0x16, bytes.fromhex(raw)[::-1] + payload)
                    except ValueError:
                        pass
            for company, data in (device.get("ManufacturerData") or {}).items():
                try:
                    payload = bytes(bytearray(int(value) for value in data))
                except Exception:
                    continue
                company_id = int(company)
                add_ad(ad, 0xff,
                       bytes([company_id & 0xff, (company_id >> 8) & 0xff]) + payload)

            print("TM_BLE " + json.dumps({
                "address": address,
                "name": name,
                "rssi": rssi,
                "address_type": type_label,
                "adv_hex": ad.hex(),
            }, separators=(",", ":")))
        sys.stdout.flush()
    finally:
        try:
            adapter.StopDiscovery()
        except Exception:
            pass
    return 0


if __name__ == "__main__":
    sys.exit(main())
