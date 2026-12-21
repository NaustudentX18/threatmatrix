/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "wifi_monitor.h"

#include "network.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <sys/wait.h>

namespace platform {
namespace {

struct BandChannels {
    std::vector<int> channels_24;
    std::vector<int> channels_5;
    std::vector<int> channels_6;
    std::vector<int> channels_other;
};

bool looks_like_interface(const std::string& iface) {
    return is_valid_interface_name(iface);
}

std::string trim(std::string text) {
    std::size_t begin = 0;
    while (begin < text.size() && std::isspace(static_cast<unsigned char>(text[begin]))) {
        ++begin;
    }
    std::size_t end = text.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(begin, end - begin);
}

char band_for_frequency(int frequency_mhz) {
    if (frequency_mhz >= 2400 && frequency_mhz < 2500) {
        return '2';
    }
    if (frequency_mhz >= 4900 && frequency_mhz < 5925) {
        return '5';
    }
    if (frequency_mhz >= 5925 && frequency_mhz < 7125) {
        return '6';
    }
    return '?';
}

std::vector<ChannelHop> fallback_channels_24() {
    std::vector<ChannelHop> channels;
    for (int channel = 1; channel <= 13; ++channel) {
        channels.push_back(ChannelHop{channel, 2407 + channel * 5, '2'});
    }
    return channels;
}

std::string interface_phy_name(const std::string& iface) {
    const std::filesystem::path link = std::filesystem::path("/sys/class/net") / iface / "phy80211";
    std::error_code error;
    const std::filesystem::path resolved = std::filesystem::canonical(link, error);
    if (!error && !resolved.empty()) {
        return resolved.filename().string();
    }
    error.clear();
    const std::filesystem::path target = std::filesystem::read_symlink(link, error);
    if (!error && !target.empty()) {
        return target.filename().string();
    }
    return {};
}

std::string run_iw_phy_info(const std::string& phy) {
    const std::string command = "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; timeout 10 iw phy " +
                                phy + " info 2>/dev/null";
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        return {};
    }
    std::string output;
    char buffer[4096];
    while (std::size_t read = std::fread(buffer, 1, sizeof(buffer), pipe)) {
        output.append(buffer, read);
        if (output.size() > 256 * 1024) {
            break;
        }
    }
    pclose(pipe);
    return output;
}

std::vector<int> order_band(const std::vector<int>& supported, const std::vector<int>& priority) {
    std::vector<int> ordered;
    std::set<int> seen;
    const std::set<int> available(supported.begin(), supported.end());
    for (int channel : priority) {
        if (available.count(channel) && seen.insert(channel).second) {
            ordered.push_back(channel);
        }
    }
    std::vector<int> remaining;
    for (int channel : supported) {
        if (seen.insert(channel).second) {
            remaining.push_back(channel);
        }
    }
    std::sort(remaining.begin(), remaining.end());
    ordered.insert(ordered.end(), remaining.begin(), remaining.end());
    return ordered;
}

} // namespace

std::vector<ChannelHop> parse_iw_phy_channels(const std::string& iw_phy_info) {
    std::vector<ChannelHop> channels;
    std::set<int> seen_channels;
    bool in_frequencies = false;
    std::istringstream stream(iw_phy_info);
    std::string line;
    while (std::getline(stream, line)) {
        if (line.find("Frequencies:") != std::string::npos) {
            in_frequencies = true;
            continue;
        }
        if (!in_frequencies) {
            continue;
        }
        const std::string trimmed = trim(line);
        if (trimmed.empty()) {
            continue;
        }
        if (trimmed.front() != '*') {
            in_frequencies = false;
            continue;
        }
        if (line.find("(disabled)") != std::string::npos) {
            continue;
        }
        const std::size_t mhz = line.find(" MHz");
        const std::size_t open = line.find('[');
        const std::size_t close = line.find(']');
        if (mhz == std::string::npos || open == std::string::npos || close == std::string::npos ||
            close <= open) {
            continue;
        }
        int frequency = 0;
        int channel = 0;
        try {
            frequency = static_cast<int>(std::stod(trimmed.substr(2, mhz - 2)));
            channel = std::stoi(line.substr(open + 1, close - open - 1));
        }
        catch (...) {
            continue;
        }
        if (frequency <= 0 || channel <= 0 || !seen_channels.insert(channel).second) {
            continue;
        }
        channels.push_back(ChannelHop{channel, frequency, band_for_frequency(frequency)});
    }
    return channels;
}

std::vector<int> make_hop_plan(const std::vector<ChannelHop>& channels) {
    std::vector<int> band_24_supported;
    std::vector<int> band_5_supported;
    std::vector<int> band_6_supported;
    for (const auto& hop : channels) {
        if (hop.band == '2') {
            band_24_supported.push_back(hop.channel);
        }
        else if (hop.band == '5') {
            band_5_supported.push_back(hop.channel);
        }
        else if (hop.band == '6') {
            band_6_supported.push_back(hop.channel);
        }
    }
    const std::vector<int> priority_24{1, 6, 11, 2, 3, 4, 5, 7, 8, 9, 10, 12, 13, 14};
    const std::vector<int> priority_5{36,  40,  44,  48,  149, 153, 157, 161, 165, 52,  56,  60,  64,  100,
                                      104, 108, 112, 116, 120, 124, 128, 132, 136, 140, 144, 169, 173, 177};
    const std::vector<int> priority_6{5, 21, 37, 53, 69, 85, 101, 117, 133, 149, 165, 181, 197, 213, 229};
    const std::vector<int> ordered_24 = order_band(band_24_supported, priority_24);
    const std::vector<int> ordered_5 = order_band(band_5_supported, priority_5);
    const std::vector<int> ordered_6 = order_band(band_6_supported, priority_6);

    std::vector<int> plan;
    const std::size_t max_size = std::max({ordered_24.size(), ordered_5.size(), ordered_6.size()});
    for (std::size_t index = 0; index < max_size; ++index) {
        if (index < ordered_24.size()) {
            plan.push_back(ordered_24[index]);
        }
        if (index < ordered_5.size()) {
            plan.push_back(ordered_5[index]);
        }
        if (index < ordered_6.size()) {
            plan.push_back(ordered_6[index]);
        }
    }
    return plan;
}

std::string format_channel_bands(const std::vector<ChannelHop>& channels) {
    bool band_24 = false;
    bool band_5 = false;
    bool band_6 = false;
    for (const auto& hop : channels) {
        if (hop.band == '2') {
            band_24 = true;
        }
        else if (hop.band == '5') {
            band_5 = true;
        }
        else if (hop.band == '6') {
            band_6 = true;
        }
    }
    std::string bands;
    auto append = [&](const char* name) {
        if (!bands.empty()) {
            bands += "+";
        }
        bands += name;
    };
    if (band_24) {
        append("2.4");
    }
    if (band_5) {
        append("5");
    }
    if (band_6) {
        append("6");
    }
    if (bands.empty()) {
        return "2.4 GHz";
    }
    return bands + " GHz";
}

std::vector<ChannelHop> supported_interface_channels(const std::string& iface) {
    if (!looks_like_interface(iface)) {
        return {};
    }
    const std::string phy = interface_phy_name(iface);
    if (!phy.empty()) {
        const std::vector<ChannelHop> parsed = parse_iw_phy_channels(run_iw_phy_info(phy));
        if (!parsed.empty()) {
            return parsed;
        }
    }
    return fallback_channels_24();
}

std::string channel_plan_summary(const std::string& iface) {
    const std::vector<ChannelHop> channels = supported_interface_channels(iface);
    return format_channel_bands(channels);
}

// Bound every iw/airmon-ng call: a wedged rtl8821au driver holds the nl80211
// mutex and would otherwise block the app's UI thread forever (the 2026-12-21
// device wedge). timeout(1) is coreutils; if it is missing the fallback runs
// the command unbounded, exactly as before.

std::string monitor_start_script(const std::string& iface) {
    if (!is_valid_interface_name(iface)) {
        return {};
    }
    return "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
           "ip link set " +
           iface +
           " up 2>/dev/null || true; "
           "timeout 10 airmon-ng start " +
           iface +
           " 2>&1; "
           "timeout 5 ip link set " +
           iface + "mon up 2>/dev/null || true; true";
}

std::string channel_hop_script(const std::string& iface) {
    if (!is_valid_interface_name(iface)) {
        return {};
    }
    const std::vector<ChannelHop> channels = supported_interface_channels(iface);
    std::vector<int> plan = make_hop_plan(channels);
    if (plan.empty()) {
        for (const auto& hop : fallback_channels_24()) {
            plan.push_back(hop.channel);
        }
    }
    std::string list;
    for (std::size_t index = 0; index < plan.size(); ++index) {
        if (index) {
            list += ' ';
        }
        list += std::to_string(plan[index]);
    }
    // Interleaved 2.4/5/6 GHz order keeps both bands visited within a second
    // or two instead of waiting for a full 2.4 GHz sweep before 5 GHz starts.
    return "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
           "while true; do for c in " +
           list + "; do timeout 5 iw dev " + iface + " set channel $c 2>/dev/null; sleep 0.2; done; done";
}

bool set_interface_channel(const std::string& iface, int channel) {
    if (!is_valid_interface_name(iface) || channel <= 0 || channel > 233) {
        return false;
    }
    const std::string script = "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; timeout 5 iw dev " +
                               iface + " set channel " + std::to_string(channel);
    const std::string command = "sudo -n /bin/sh -c '" + script + "' >/dev/null 2>&1";
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe) {
        return false;
    }
    const int status = pclose(pipe);
    return status >= 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

void cleanup_monitor(const std::string& iface, const std::string& monitor_iface) {
    if (!is_valid_interface_name(iface) && !is_valid_interface_name(monitor_iface)) {
        return;
    }
    std::string script = "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; ";
    if (is_valid_interface_name(monitor_iface)) {
        script += "timeout 5 ip link del " + monitor_iface + " 2>/dev/null; timeout 10 airmon-ng stop " +
                  monitor_iface + " >/dev/null 2>&1; ";
    }
    if (is_valid_interface_name(iface)) {
        script += "timeout 10 airmon-ng stop " + iface + " >/dev/null 2>&1; timeout 5 ip link set " + iface +
                  " up 2>/dev/null || true; ";
    }
    script += "true";
    const std::string command = "sudo -n /bin/sh -c '" + script + "' >/dev/null 2>&1";
    FILE* pipe = popen(command.c_str(), "r");
    if (pipe) {
        pclose(pipe);
    }
}

std::string attack_monitor_start(const std::string& attack_iface) {
    if (!is_valid_interface_name(attack_iface)) {
        return {};
    }
    // Bring the uplink up, add a monitor VIF next to it, and bring the VIF
    // up. The uplink must be UP first: adding a monitor VIF while the
    // interface is DOWN deadlocks the rtl8821au driver (multiple D-state
    // iw/sudo processes). airmon-ng is avoided here: on iwlwifi it renames
    // or fails in ways that make the VIF undiscoverable; the explicit
    // sequence is what the kernel accepts.
    const std::string script = "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
                               "ip link set " +
                               attack_iface +
                               " up 2>/dev/null || true; "
                               "timeout 10 iw dev " +
                               attack_iface + " interface add " + attack_iface +
                               "mon type monitor 2>/dev/null || true; "
                               "timeout 5 ip link set " +
                               attack_iface + "mon up 2>/dev/null || true; true";
    const std::string command = "sudo -n /bin/sh -c '" + script + "' >/dev/null 2>&1";
    FILE* pipe = popen(command.c_str(), "r");
    if (pipe) {
        pclose(pipe);
    }
    const std::string monitor_iface = find_monitor_interface(attack_iface);
    if (monitor_iface.empty()) {
        return {};
    }
    return monitor_iface;
}

void attack_restore(const std::string& attack_iface) {
    if (!is_valid_interface_name(attack_iface)) {
        return;
    }
    const std::string script = "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
                               "timeout 5 ip link del " +
                               attack_iface +
                               "mon 2>/dev/null || true; "
                               "ip link set " +
                               attack_iface + " up 2>/dev/null || true; true";
    const std::string command = "sudo -n /bin/sh -c '" + script + "' >/dev/null 2>&1";
    FILE* pipe = popen(command.c_str(), "r");
    if (pipe) {
        pclose(pipe);
    }
}

void recover_stale_radio_state() {
    const std::string iface = pick_monitor_interface();
    if (iface.empty()) {
        return;
    }
    std::string monitor = find_monitor_interface(iface);
    if (monitor.empty()) {
        // pick_monitor_interface() may have returned an existing monitor VIF
        // when no managed base interface was present.
        std::ifstream type_file("/sys/class/net/" + iface + "/type");
        int type = 0;
        if (type_file >> type && (type == 801 || type == 803)) {
            monitor = iface;
        }
    }
    if (monitor.empty()) {
        return;
    }
    if (monitor == iface) {
        cleanup_monitor({}, monitor);
    }
    else {
        cleanup_monitor(iface, monitor);
    }
}

void cleanup_ap(const std::string& iface) {
    if (!is_valid_interface_name(iface)) {
        return;
    }
    const std::string script = "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
                               "ip addr flush dev " +
                               iface + " 2>/dev/null; timeout 10 iw dev " + iface +
                               " set type managed 2>/dev/null; timeout 5 ip link set " + iface +
                               " up 2>/dev/null || true; true";
    const std::string command = "sudo -n /bin/sh -c '" + script + "' >/dev/null 2>&1";
    FILE* pipe = popen(command.c_str(), "r");
    if (pipe) {
        pclose(pipe);
    }
}

} // namespace platform
