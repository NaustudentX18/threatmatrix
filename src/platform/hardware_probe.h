/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>
#include <vector>

namespace platform {

// Lists serial device nodes directly under `dev_root` (default "/dev") whose
// names look like a UART: ttyS*, ttyAMA*, ttyUSB*, ttyACM*, ttyGS*, gps*.
// Sorted, no duplicates. Pure filesystem read; safe on the host.
std::vector<std::string> list_serial_ports(const std::string& dev_root = "/dev");

// Searches each root (a file or a directory tree up to two levels deep) for
// a small text attribute containing any of `tokens` case-insensitively. Used
// for real hardware probes against sysfs/device-tree metadata (chip names,
// driver modalias, USB product strings) without touching the hardware.
// Returns the first matching path, or empty when nothing matched.
std::string find_hardware_token(const std::vector<std::string>& roots,
                                const std::vector<std::string>& tokens);

// True when a gpsd control socket exists at a conventional path.
bool gpsd_socket_present();

} // namespace platform
