/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>
#include <vector>

namespace platform {

// A channel supported by the wireless PHY, parsed from `iw phy <phy> info`.
struct ChannelHop {
    int channel{0};
    int frequency_mhz{0};
    char band{'?'}; // '2' = 2.4 GHz, '5' = 5 GHz, '6' = 6 GHz
};

std::vector<ChannelHop> parse_iw_phy_channels(const std::string& iw_phy_info);
std::vector<int> make_hop_plan(const std::vector<ChannelHop>& channels);
std::string format_channel_bands(const std::vector<ChannelHop>& channels);
std::vector<ChannelHop> supported_interface_channels(const std::string& iface);
std::string channel_plan_summary(const std::string& iface);

// Shell script to put the dedicated (non-uplink) interface into monitor mode.
std::string monitor_start_script(const std::string& iface);

// Shell script (run as root) that hops the monitor interface across every
// non-disabled channel the PHY supports, interleaving 2.4/5/6 GHz bands.
// Invalid interface name yields an empty script.
std::string channel_hop_script(const std::string& iface);

// Restore the base interface to managed mode and remove any monitor VIF.
void cleanup_monitor(const std::string& iface, const std::string& monitor_iface);

// Tune a monitor interface to one channel (root, validated interface name and
// channel range). Returns false when the iw command fails or inputs are invalid.
bool set_interface_channel(const std::string& iface, int channel);

// Host-only attack window support. On a machine whose only radio is the
// uplink (the desktop host), active attacks must temporarily drop the uplink
// into monitor mode and bring it back afterwards. These helpers do exactly
// that, with the same names the app already uses for interface cleanup.
//
// `attack_iface` is the interface that will be switched (the uplink when no
// dedicated radio exists). Returns the monitor interface name on success.
std::string attack_monitor_start(const std::string& attack_iface);

// Restore `attack_iface` to managed mode, remove its monitor VIF and bring
// the link back up. Safe when nothing was switched.
void attack_restore(const std::string& attack_iface);

// Restore an AP interface to managed mode without touching other interfaces.
void cleanup_ap(const std::string& iface);

// Startup recovery: if a previous run died while the dedicated radio was in
// monitor mode, remove the orphaned monitor VIF and restore managed mode.
// Never touches the uplink radio. Safe to call when nothing was switched.
void recover_stale_radio_state();

} // namespace platform
