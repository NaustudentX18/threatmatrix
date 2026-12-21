/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>
#include <vector>

namespace platform {

// Wireless interfaces discovered from /sys/class/net (sorted).
std::vector<std::string> wireless_interfaces();

// Interface carrying the default route (IPv4 route table), empty if none.
std::string default_route_interface();

// Best wireless interface for scanning: prefers a wireless interface that is
// not the default-route uplink (wlan1), falling back to the uplink.
std::string pick_wireless_interface();

// Wireless interface for monitor/AP work: only returns an interface that is
// not the default-route uplink, so the house uplink (wlan0) is never switched
// to monitor by accident. Empty when no second radio exists.
std::string pick_monitor_interface();

// "192.168.4.0/24" for the IPv4 address of `iface`, empty when none.
std::string local_ipv4_cidr(const std::string& iface);

// Host IPv4 address of `iface` (e.g. "192.168.4.1"), empty when none.
std::string local_ipv4_address(const std::string& iface);

// Any interface whose kernel type is IEEE 802.11 radiotap (monitor). Prefers
// one derived from `base` (base+"mon" or any monitor iface when base empty).
std::string find_monitor_interface(const std::string& base = {});

// Last path component of a sysfs PHY link target (e.g. "../../../phy1" ->
// "phy1"). Returns empty when the target has no valid phyN name.
std::string parse_phy_name(const std::string& link_target);

// phyN backing `iface` (from /sys/class/net/<iface>/phy80211), or empty.
std::string wireless_phy_name(const std::string& iface);

// True when `phy` is a safe phyN identifier suitable for a command argument.
bool is_valid_phy_name(const std::string& phy);

// True when `iface` name is safe to place in an internal shell script.
bool is_valid_interface_name(const std::string& iface);

} // namespace platform
