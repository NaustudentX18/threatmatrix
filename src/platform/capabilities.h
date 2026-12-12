/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace platform {

// A capability is a small, testable fact about the running system. Every
// gated module reads the detected capability and never assumes it.
enum class Capability {
    Filesystem = 0,
    WifiMonitor,
    WifiInject,
    WifiAp,
    BleScan,
    BleAdv,
    BleGatt,
    Nrf24,
    Cc1101,
    Nfc,
    Gps,
    Touch,
    Serial,
};

constexpr std::size_t kCapabilityCount = 13;

struct CapabilityStatus {
    bool available{false};
    // What was actually observed, or what is missing. Shown verbatim on the
    // module's unavailable screen.
    std::string detail;
};

// Stable machine id, e.g. "wifi_monitor".
const char* capability_id(Capability capability);
// Short UI label, e.g. "Wi-Fi monitor mode".
const char* capability_label(Capability capability);
// What hardware or driver would provide the capability.
const char* capability_requirement(Capability capability);

struct IwCapabilities {
    bool monitor{false};
    bool ap{false};
};

// Pure parser for `iw list` output: looks at the "Supported interface modes"
// block. Unknown or truncated output yields both flags false.
IwCapabilities parse_iw_list(const std::string& iw_list_output);

// Pure parser for `bluetoothctl --version` output ("bluetoothctl: 5.66").
// Returns an empty string when no version can be read.
std::string parse_bluez_version(const std::string& version_output);

// True when major.minor >= required_major.required_minor.
bool version_at_least(const std::string& version, int required_major, int required_minor);

// Probes the live system. Read-only and cheap; never transmits and never
// disturbs an attached module.
CapabilityStatus probe_capability(Capability capability);

// Caches probe results. refresh() re-probes everything; status() probes on
// first use. Modules ask for a fresh probe when they are opened.
class CapabilityMonitor {
public:
    void refresh();
    void invalidate();
    const CapabilityStatus& status(Capability capability);
    bool available(Capability capability);

private:
    std::array<CapabilityStatus, kCapabilityCount> statuses_{};
    std::array<bool, kCapabilityCount> probed_{};
};

// The process-wide monitor used by the shell.
CapabilityMonitor& capability_monitor();

} // namespace platform
