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
    Network,
};

constexpr std::size_t kCapabilityCount = 14;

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

// True when `name` resolves to an executable on $PATH. Fork-free (access(2)
// over the PATH dirs), so it is cheap enough to call per catalog row. Used
// for the honest "is the tool installed?" state of command-backed modules.
bool binary_exists(const char* name);

// Probes the live system. Read-only and cheap; never transmits and never
// disturbs an attached module.
CapabilityStatus probe_capability(Capability capability);

// Injection is only reported available after an explicit on-device
// aireplay-ng --test success. These helpers persist that verified state,
// bound to the radio interface/PHY/MAC that passed the test so a different
// adapter (or a swapped dongle) cannot inherit the result.
std::string format_injection_marker(const std::string& iface,
                                    const std::string& monitor_iface,
                                    const std::string& phy,
                                    const std::string& mac);
bool injection_marker_matches(const std::string& marker,
                              const std::string& iface,
                              const std::string& phy,
                              const std::string& mac);
bool set_wifi_injection_verified(const std::string& iface, const std::string& monitor_iface);
void clear_wifi_injection_verified();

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
