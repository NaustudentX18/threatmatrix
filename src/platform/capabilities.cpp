/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "capabilities.h"

#include "executable.h"
#include "paths.h"

#include <algorithm>

#include <cstdlib>

#include <unistd.h>
#include <cctype>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <sys/wait.h>

namespace platform {
namespace {

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

// Runs a command and returns its stdout. `exit_code`, when given, receives
// the command's exit code, or -1 when it could not be run or did not exit
// normally, so a probe can tell "the hardware lacks this" apart from "the
// command that would have told us failed".
std::string read_command(const char* command, int* exit_code = nullptr) {
    std::string output;
    if (exit_code != nullptr) {
        *exit_code = -1;
    }
    // User services often lack the system sbin dirs on PATH; `iw` lives in
    // /usr/sbin, so extend PATH for the shell that runs the probe.
    const std::string shell_command =
        std::string("PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\" ") + command;
    FILE* pipe = popen(shell_command.c_str(), "r");
    if (!pipe) {
        return output;
    }
    std::array<char, 512> buffer{};
    while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
        output += buffer.data();
    }
    const int wait_status = pclose(pipe);
    if (exit_code != nullptr && wait_status >= 0 && WIFEXITED(wait_status)) {
        *exit_code = WEXITSTATUS(wait_status);
    }
    return output;
}

bool command_exists(const char* name) {
    return !find_executable(name).empty();
}

std::vector<std::string> wireless_interfaces() {
    std::vector<std::string> interfaces;
    std::error_code error;
    const std::filesystem::path net("/sys/class/net");
    if (!std::filesystem::is_directory(net, error)) {
        return interfaces;
    }
    for (const auto& entry : std::filesystem::directory_iterator(net, error)) {
        if (error) {
            break;
        }
        const auto name = entry.path().filename().string();
        if (std::filesystem::exists(entry.path() / "wireless", error) ||
            std::filesystem::exists(entry.path() / "phy80211", error)) {
            interfaces.push_back(name);
        }
    }
    std::sort(interfaces.begin(), interfaces.end());
    return interfaces;
}

std::string join(const std::vector<std::string>& values, const char* separator) {
    std::string result;
    for (std::size_t index = 0; index < values.size(); ++index) {
        if (index != 0) {
            result += separator;
        }
        result += values[index];
    }
    return result;
}

bool bluetooth_adapter_present() {
    std::error_code error;
    const std::filesystem::path adapters("/sys/class/bluetooth");
    if (!std::filesystem::is_directory(adapters, error)) {
        return false;
    }
    for (const auto& entry : std::filesystem::directory_iterator(adapters, error)) {
        if (error) {
            break;
        }
        if (entry.path().filename().string().rfind("hci", 0) == 0) {
            return true;
        }
    }
    return false;
}

bool input_device_named(const char* needle) {
    std::ifstream devices("/proc/bus/input/devices");
    if (!devices) {
        return false;
    }
    std::string line;
    while (std::getline(devices, line)) {
        if (line.rfind("N: Name=", 0) == 0 && lowercase(line).find(needle) != std::string::npos) {
            return true;
        }
    }
    return false;
}

bool module_present(const char* sysfs_glob) {
    std::error_code error;
    return std::filesystem::exists(sysfs_glob, error);
}

std::string unsupported(const char* reason) {
    return reason;
}

} // namespace

const char* capability_id(Capability capability) {
    switch (capability) {
    case Capability::Filesystem:
        return "filesystem";
    case Capability::WifiMonitor:
        return "wifi_monitor";
    case Capability::WifiInject:
        return "wifi_inject";
    case Capability::WifiAp:
        return "wifi_ap";
    case Capability::BleScan:
        return "ble_scan";
    case Capability::BleAdv:
        return "ble_adv";
    case Capability::BleGatt:
        return "ble_gatt";
    case Capability::Nrf24:
        return "nrf24";
    case Capability::Cc1101:
        return "cc1101";
    case Capability::Nfc:
        return "nfc";
    case Capability::Gps:
        return "gps";
    case Capability::Touch:
        return "touch";
    case Capability::Serial:
        return "serial";
    }
    return "unknown";
}

const char* capability_label(Capability capability) {
    switch (capability) {
    case Capability::Filesystem:
        return "Writable loot storage";
    case Capability::WifiMonitor:
        return "Wi-Fi monitor mode";
    case Capability::WifiInject:
        return "Wi-Fi packet injection";
    case Capability::WifiAp:
        return "Wi-Fi access-point mode";
    case Capability::BleScan:
        return "Bluetooth LE scanning";
    case Capability::BleAdv:
        return "Bluetooth LE advertising";
    case Capability::BleGatt:
        return "Bluetooth GATT client";
    case Capability::Nrf24:
        return "NRF24L01+ module";
    case Capability::Cc1101:
        return "CC1101 module";
    case Capability::Nfc:
        return "NFC / RFID module";
    case Capability::Gps:
        return "GPS receiver";
    case Capability::Touch:
        return "Touch controller";
    case Capability::Serial:
        return "Serial port";
    }
    return "Unknown capability";
}

const char* capability_requirement(Capability capability) {
    switch (capability) {
    case Capability::Filesystem:
        return "a writable directory for captures";
    case Capability::WifiMonitor:
        return "a Wi-Fi interface whose driver supports monitor mode";
    case Capability::WifiInject:
        return "a monitor-mode interface proven to transmit injected frames";
    case Capability::WifiAp:
        return "a Wi-Fi driver with AP mode, plus hostapd and dnsmasq";
    case Capability::BleScan:
        return "a Bluetooth adapter managed by BlueZ";
    case Capability::BleAdv:
        return "a Bluetooth LE adapter with advertising support under BlueZ";
    case Capability::BleGatt:
        return "a Bluetooth LE adapter with working GATT client operations";
    case Capability::Nrf24:
        return "an NRF24L01+ module on SPI or USB-SPI";
    case Capability::Cc1101:
        return "a CC1101 module on SPI or USB-SPI";
    case Capability::Nfc:
        return "a PN532, Chameleon Ultra or ST25R3916 reader";
    case Capability::Gps:
        return "a USB or UART GPS receiver emitting NMEA sentences";
    case Capability::Touch:
        return "a touch controller exposed as an input device";
    case Capability::Serial:
        return "a UART path exposed by the device";
    }
    return "unknown hardware";
}

IwCapabilities parse_iw_list(const std::string& iw_list_output) {
    IwCapabilities capabilities;
    std::istringstream stream(iw_list_output);
    std::string line;
    bool in_modes = false;
    while (std::getline(stream, line)) {
        const std::string lowered = lowercase(line);
        if (lowered.find("supported interface modes") != std::string::npos) {
            in_modes = true;
            continue;
        }
        if (!in_modes) {
            continue;
        }

        const auto first = lowered.find_first_not_of(" \t");
        if (first == std::string::npos || lowered[first] != '*') {
            // A blank line or the next section header ends the mode list.
            in_modes = false;
            continue;
        }

        std::string mode = lowered.substr(first + 1);
        const auto mode_begin = mode.find_first_not_of(" \t");
        if (mode_begin == std::string::npos) {
            continue;
        }
        mode = mode.substr(mode_begin);
        const auto mode_end = mode.find_last_not_of(" \t");
        mode = mode.substr(0, mode_end + 1);

        if (mode == "monitor") {
            capabilities.monitor = true;
        }
        else if (mode == "ap" || mode == "ap/vlan") {
            capabilities.ap = true;
        }
    }
    return capabilities;
}

std::string parse_bluez_version(const std::string& version_output) {
    std::istringstream stream(version_output);
    std::string token;
    while (stream >> token) {
        if (std::isdigit(static_cast<unsigned char>(token[0])) != 0 && token.find('.') != std::string::npos) {
            return token;
        }
    }
    return {};
}

bool version_at_least(const std::string& version, int required_major, int required_minor) {
    int major = 0;
    int minor = 0;
    if (std::sscanf(version.c_str(), "%d.%d", &major, &minor) != 2) {
        return false;
    }
    if (major != required_major) {
        return major > required_major;
    }
    return minor >= required_minor;
}

bool binary_exists(const char* name) {
    if (name == nullptr || name[0] == '\0') {
        return false;
    }
    return !find_executable(name).empty();
}

CapabilityStatus probe_capability(Capability capability) {
    CapabilityStatus status;
    switch (capability) {
    case Capability::Filesystem: {
        std::string error;
        const std::string root = data_root();
        if (!ensure_directory(root, error)) {
            status.detail = "loot root not writable: " + error;
            break;
        }

        // create_directories succeeds when the path already exists, even when
        // it is read-only, full or owned by another user, so prove writability
        // with a real file instead of trusting the directory's existence.
        const std::filesystem::path probe = std::filesystem::path(root) / ".threatmatrix-write-probe";
        std::error_code remove_error;
        {
            std::ofstream stream(probe, std::ios::binary | std::ios::trunc);
            if (!stream) {
                status.detail = "loot root not writable: " + std::string(std::strerror(errno));
                break;
            }
            stream << "probe";
            stream.flush();
            if (!stream) {
                status.detail = "loot root not writable: write failed";
                stream.close();
                std::filesystem::remove(probe, remove_error);
                break;
            }
        }
        std::filesystem::remove(probe, remove_error);

        status.available = true;
        status.detail = "loot root " + root;
        break;
    }
    case Capability::WifiMonitor:
    case Capability::WifiAp: {
        const auto interfaces = wireless_interfaces();
        if (interfaces.empty()) {
            status.detail = unsupported("no wireless interface detected");
            break;
        }
        if (!command_exists("iw")) {
            status.detail =
                "iw is not installed; cannot confirm interface modes on " + join(interfaces, ", ");
            break;
        }
        int iw_exit = 0;
        const auto modes = parse_iw_list(read_command("timeout 10 iw list 2>/dev/null", &iw_exit));
        if (iw_exit != 0) {
            // Empty output from a failed command is not evidence about the
            // radio; say what actually went wrong.
            status.detail = "`iw list` failed (exit " + std::to_string(iw_exit) +
                            "); cannot read interface modes on " + join(interfaces, ", ");
            break;
        }
        const bool wanted = capability == Capability::WifiMonitor ? modes.monitor : modes.ap;
        if (wanted) {
            status.available = true;
            status.detail = join(interfaces, ", ");
        }
        else {
            status.detail = std::string(capability == Capability::WifiMonitor ? "monitor" : "AP") +
                            " mode not reported by the driver on " + join(interfaces, ", ");
        }
        break;
    }
    case Capability::WifiInject: {
        // Only report injection after an explicit on-device self-test wrote
        // the verification marker. Never claim it from `iw list` alone.
        const std::filesystem::path marker =
            std::filesystem::path(data_root()) / "wifi_inject_verified";
        std::ifstream file(marker);
        std::string line;
        if (std::getline(file, line) && !line.empty()) {
            status.available = true;
            status.detail = "verified injection: " + line;
        }
        else {
            status.detail = "packet injection is not verified on this device; run Wi-Fi > Injection test";
        }
        break;
    }
    case Capability::BleScan: {
        if (!bluetooth_adapter_present()) {
            status.detail = "no Bluetooth adapter found";
            break;
        }
        // The gating doc defines ble_scan as "adapter present and scanning".
        // An adapter registered with the kernel says nothing about rfkill, a
        // running bluetoothd or a working scan, and no verified scan probe
        // exists yet (M0). Stay unavailable rather than claim it.
        status.detail = "adapter present; scanning not verified on this device (M0)";
        break;
    }
    case Capability::BleAdv:
    case Capability::BleGatt: {
        const char* what =
            capability == Capability::BleAdv ? "LE advertising" : "GATT client operations";
        if (!bluetooth_adapter_present()) {
            status.detail = "no Bluetooth adapter found";
            break;
        }
        int version_exit = 0;
        const std::string version =
            parse_bluez_version(read_command("bluetoothctl --version 2>/dev/null", &version_exit));
        if (version_exit != 0) {
            status.detail = "`bluetoothctl --version` failed (exit " + std::to_string(version_exit) + ")";
            break;
        }
        if (version.empty()) {
            status.detail = "BlueZ version could not be read";
            break;
        }
        if (!version_at_least(version, 5, 55)) {
            status.detail = "BlueZ " + version + " is older than the required 5.55";
            break;
        }
        // An adapter plus a recent BlueZ does not prove the adapter can
        // advertise or that GATT operations succeed, and no verified probe
        // exists yet (M0). Like wifi_inject, this stays unavailable until a
        // real check lands: a gate that reports a capability it did not
        // observe is the one thing this shell must never do.
        status.detail = "adapter present, BlueZ " + version + "; " + what +
                        " not verified on this device (M0)";
        break;
    }
    case Capability::Nrf24:
        status.detail = module_present("/dev/spidev0.0")
                            ? "SPI device present but no NRF24 probe is implemented"
                            : "NO MODULE DETECTED — NRF24L01+ not attached (SPI / USB-SPI)";
        break;
    case Capability::Cc1101:
        status.detail = module_present("/dev/spidev0.0")
                            ? "SPI device present but no CC1101 probe is implemented"
                            : "NO MODULE DETECTED — CC1101 not attached (SPI / USB-SPI)";
        break;
    case Capability::Nfc:
        status.detail = "NO MODULE DETECTED — no PN532 / Chameleon Ultra / ST25R3916 found";
        break;
    case Capability::Gps:
        status.detail = "NO MODULE DETECTED — no GPS receiver found (USB / UART)";
        break;
    case Capability::Touch:
        if (input_device_named("touch")) {
            status.available = true;
            status.detail = "touch input device present";
        }
        else {
            status.detail = "no touch input device";
        }
        break;
    case Capability::Serial:
        status.detail = "no serial path is verified for this device (see docs/DEVICE-NOTES.md, M0)";
        break;
    }
    return status;
}

bool set_wifi_injection_verified(const std::string& detail) {
    std::string error;
    const std::string root = data_root();
    if (!ensure_directory(root, error)) {
        return false;
    }
    const std::string path = root + "/wifi_inject_verified";
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    if (!stream) {
        return false;
    }
    stream << detail << "\n";
    stream.close();
    return static_cast<bool>(stream);
}

void clear_wifi_injection_verified() {
    std::error_code error;
    std::filesystem::remove(std::filesystem::path(data_root()) / "wifi_inject_verified", error);
}

void CapabilityMonitor::refresh() {
    for (std::size_t index = 0; index < kCapabilityCount; ++index) {
        statuses_[index] = probe_capability(static_cast<Capability>(index));
        probed_[index] = true;
    }
}

void CapabilityMonitor::invalidate() {
    probed_.fill(false);
}

const CapabilityStatus& CapabilityMonitor::status(Capability capability) {
    const auto index = static_cast<std::size_t>(capability);
    if (index >= kCapabilityCount) {
        static const CapabilityStatus unknown{};
        return unknown;
    }
    if (!probed_[index]) {
        statuses_[index] = probe_capability(capability);
        probed_[index] = true;
    }
    return statuses_[index];
}

bool CapabilityMonitor::available(Capability capability) {
    return status(capability).available;
}

CapabilityMonitor& capability_monitor() {
    static CapabilityMonitor monitor;
    return monitor;
}

} // namespace platform
