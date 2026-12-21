#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
#
# SPDX-License-Identifier: MIT
"""BLE GATT recon via BlueZ D-Bus: list services/chars/descriptors, read, write, notify."""
import argparse
import json
import os
import shutil
import subprocess
import sys
import time

import dbus


def addr_to_path(address):
    return "dev_" + address.upper().replace(":", "_")


def find_adapter(bus):
    manager = dbus.Interface(bus.get_object("org.bluez", "/"),
                             "org.freedesktop.DBus.ObjectManager")
    objects = manager.GetManagedObjects()
    for path, interfaces in objects.items():
        if "org.bluez.Adapter1" in interfaces:
            return path, objects
    return None, objects


def find_device_path(manager, address):
    for path, interfaces in manager.GetManagedObjects().items():
        dev = interfaces.get("org.bluez.Device1")
        if dev and str(dev.get("Address", "")).upper() == address.upper():
            return path, dev
    return None, None


def connect_device(bus, adapter_path, address):
    manager = dbus.Interface(bus.get_object("org.bluez", "/"),
                             "org.freedesktop.DBus.ObjectManager")
    dev_path, dev = find_device_path(manager, address)
    if dev_path is None:
        # btmgmt discovery does not create BlueZ Device1 objects; ask
        # bluetoothctl (same BlueZ daemon) to discover and connect once.
        tool = shutil.which("bluetoothctl") or "/usr/bin/bluetoothctl"
        env = dict(os.environ)
        env["PATH"] = env.get("PATH", "") + ":/usr/local/sbin:/usr/sbin:/sbin"
        try:
            subprocess.run([tool, "--timeout", "12", "connect", address],
                           capture_output=True, text=True, timeout=16, env=env, check=False)
        except Exception:
            pass
        dev_path, dev = find_device_path(manager, address)
    if dev_path is None:
        print(f"GATT error: BlueZ could not discover {address}", file=sys.stderr)
        return None, None
    device = dbus.Interface(bus.get_object("org.bluez", dev_path), "org.bluez.Device1")
    try:
        props = dbus.Interface(bus.get_object("org.bluez", dev_path),
                               "org.freedesktop.DBus.Properties")
        if not bool(props.Get("org.bluez.Device1", "Connected")):
            device.Connect()
    except Exception as exc:
        if "Already Connected" not in str(exc) and "AlreadyConnected" not in str(exc):
            print(f"GATT error: connect failed: {exc}", file=sys.stderr)
            return None, None
    return dev_path, device


def gatt_objects(manager, dev_path):
    objects = manager.GetManagedObjects()
    services, chars, descs = [], [], []
    prefix = dev_path + "/"
    for path in sorted(objects):
        if not path.startswith(prefix):
            continue
        interfaces = objects[path]
        if "org.bluez.GattService1" in interfaces:
            item = interfaces["org.bluez.GattService1"]
            services.append((path, str(item.get("UUID", "")), bool(item.get("Primary", False))))
        if "org.bluez.GattCharacteristic1" in interfaces:
            item = interfaces["org.bluez.GattCharacteristic1"]
            flags = [str(f) for f in item.get("Flags", [])]
            chars.append((path, str(item.get("UUID", "")), flags))
        if "org.bluez.GattDescriptor1" in interfaces:
            item = interfaces["org.bluez.GattDescriptor1"]
            descs.append((path, str(item.get("UUID", ""))))
    return services, chars, descs


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--address", required=True)
    parser.add_argument("--action", choices=["list", "read", "write", "notify"], default="list")
    parser.add_argument("--uuid", default="")
    parser.add_argument("--value", default="", help="hex bytes for write")
    parser.add_argument("--seconds", type=int, default=5)
    parser.add_argument("--read-all", action="store_true")
    parser.add_argument("--write-test", action="store_true")
    parser.add_argument("--notify-test", action="store_true")
    args = parser.parse_args()

    bus = dbus.SystemBus(private=True)
    adapter_path, _ = find_adapter(bus)
    if not adapter_path:
        print("GATT error: no BlueZ adapter", file=sys.stderr)
        return 1
    dev_path, device = connect_device(bus, adapter_path, args.address)
    if not dev_path:
        return 1
    manager = dbus.Interface(bus.get_object("org.bluez", "/"),
                             "org.freedesktop.DBus.ObjectManager")
    try:
        time.sleep(1.5)
        services, chars, descs = gatt_objects(manager, dev_path)
        for path, uuid, primary in services:
            print(f"GATT service {uuid} primary={1 if primary else 0} path={path}")
        for path, uuid, flags in chars:
            print(f"GATT char {uuid} flags={','.join(flags)} path={path}")
        for path, uuid in descs:
            print(f"GATT descriptor {uuid} path={path}")
        if not services and args.action == "list":
            print("GATT error: no services discovered (device not connected or not a LE peripheral)", file=sys.stderr)
            return 1
        if args.read_all:
            for path, uuid, flags in chars:
                if "read" not in flags:
                    continue
                try:
                    obj = dbus.Interface(bus.get_object("org.bluez", path), "org.bluez.GattCharacteristic1")
                    value = obj.ReadValue({})
                    data = bytes(bytearray(int(b) for b in value))
                    print(f"GATT value {uuid} {data.hex()}")
                except Exception as exc:
                    print(f"GATT error: read {uuid}: {exc}", file=sys.stderr)
        if args.write_test:
            for path, uuid, flags in chars:
                if "write" in flags or "write-without-response" in flags:
                    try:
                        obj = dbus.Interface(bus.get_object("org.bluez", path), "org.bluez.GattCharacteristic1")
                        obj.WriteValue(dbus.Array([dbus.Byte(0)], signature="y"), {})
                        print(f"GATT wrote {uuid} 00")
                    except Exception as exc:
                        print(f"GATT error: write {uuid}: {exc}", file=sys.stderr)
                    break
        if args.notify_test:
            for path, uuid, flags in chars:
                if "notify" in flags or "indicate" in flags:
                    obj = dbus.Interface(bus.get_object("org.bluez", path), "org.bluez.GattCharacteristic1")
                    def on_props(interface, changed, invalidated, u=uuid):
                        if "Value" in changed:
                            data = bytes(bytearray(int(b) for b in changed["Value"]))
                            print(f"GATT notify {u} {data.hex()}", flush=True)
                    bus.add_signal_receiver(on_props, dbus_interface="org.freedesktop.DBus.Properties",
                                            signal_name="PropertiesChanged", path=path,
                                            arg0="org.bluez.GattCharacteristic1")
                    try:
                        obj.StartNotify()
                        print(f"GATT notify started {uuid} ({args.seconds}s)", flush=True)
                        time.sleep(max(1, args.seconds))
                    except Exception as exc:
                        print(f"GATT error: notify {uuid}: {exc}", file=sys.stderr)
                    finally:
                        try:
                            obj.StopNotify()
                        except Exception:
                            pass
                    break
        target = None
        if args.uuid:
            wanted = args.uuid.lower()
            for path, uuid, _flags in chars:
                if uuid.lower() == wanted:
                    target = path
                    break
        elif args.action in ("read", "notify"):
            for path, uuid, flags in chars:
                if "read" in flags:
                    target = path
                    break
        if args.action == "read":
            if not target:
                print("GATT error: no readable characteristic matching", file=sys.stderr)
                return 1
            obj = dbus.Interface(bus.get_object("org.bluez", target), "org.bluez.GattCharacteristic1")
            value = obj.ReadValue({})
            data = bytes(bytearray(int(b) for b in value))
            uuid = next((u for p, u, _ in chars if p == target), "")
            print(f"GATT value {uuid} {data.hex()}")
            print("GATT_JSON " + json.dumps({"action": "read", "uuid": uuid, "hex": data.hex()}))
        elif args.action == "write":
            if not target:
                print("GATT error: characteristic UUID required (--uuid)", file=sys.stderr)
                return 1
            try:
                payload = bytes.fromhex(args.value.replace(" ", ""))
            except ValueError:
                print("GATT error: --value must be hex", file=sys.stderr)
                return 1
            obj = dbus.Interface(bus.get_object("org.bluez", target), "org.bluez.GattCharacteristic1")
            obj.WriteValue(dbus.Array([dbus.Byte(b) for b in payload], signature="y"), {})
            uuid = next((u for p, u, _ in chars if p == target), "")
            print(f"GATT wrote {uuid} {payload.hex()}")
        elif args.action == "notify":
            if not target:
                print("GATT error: no notifiable characteristic matching", file=sys.stderr)
                return 1
            uuid = next((u for p, u, _ in chars if p == target), "")
            obj = dbus.Interface(bus.get_object("org.bluez", target), "org.bluez.GattCharacteristic1")
            def on_props(interface, changed, invalidated):
                if "Value" in changed:
                    data = bytes(bytearray(int(b) for b in changed["Value"]))
                    print(f"GATT notify {uuid} {data.hex()}", flush=True)
            bus.add_signal_receiver(on_props, dbus_interface="org.freedesktop.DBus.Properties",
                                    signal_name="PropertiesChanged", path=target,
                                    arg0="org.bluez.GattCharacteristic1")
            try:
                obj.StartNotify()
                print(f"GATT notify started {uuid} ({args.seconds}s)", flush=True)
                time.sleep(max(1, args.seconds))
            except Exception as exc:
                print(f"GATT error: notify failed: {exc}", file=sys.stderr)
                return 1
            finally:
                try:
                    obj.StopNotify()
                except Exception:
                    pass
    finally:
        try:
            device.Disconnect()
        except Exception:
            pass
    return 0


if __name__ == "__main__":
    sys.exit(main())
