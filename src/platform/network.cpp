/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "network.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>

namespace platform {
namespace {

std::string read_first_line(const std::filesystem::path& path) {
    std::ifstream file(path);
    std::string line;
    std::getline(file, line);
    return line;
}

bool is_monitor_type(const std::filesystem::path& entry) {
    // ARPHRD_IEEE80211_RADIOTAP = 803, ARPHRD_IEEE80211 = 801.
    std::ifstream type(entry / "type");
    int value = 0;
    if (!(type >> value)) {
        return false;
    }
    return value == 801 || value == 803;
}

} // namespace

bool is_valid_interface_name(const std::string& iface) {
    if (iface.empty() || iface.size() > 32) {
        return false;
    }
    for (unsigned char ch : iface) {
        if (!(std::isalnum(ch) || ch == '_' || ch == '-' || ch == '.')) {
            return false;
        }
    }
    return true;
}

std::vector<std::string> wireless_interfaces() {
    std::vector<std::string> result;
    std::error_code error;
    const std::filesystem::path root("/sys/class/net");
    if (!std::filesystem::is_directory(root, error)) {
        return result;
    }
    for (const auto& entry : std::filesystem::directory_iterator(root, error)) {
        if (error) {
            break;
        }
        std::error_code inner;
        if (std::filesystem::exists(entry.path() / "wireless", inner) ||
            std::filesystem::exists(entry.path() / "phy80211", inner)) {
            result.push_back(entry.path().filename().string());
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::string default_route_interface() {
    // /proc/net/route: Iface Destination Gateway Flags ...; destination 00000000 is default.
    std::ifstream routes("/proc/net/route");
    std::string line;
    std::getline(routes, line); // header
    while (std::getline(routes, line)) {
        std::istringstream fields(line);
        std::string iface;
        std::string destination;
        if (fields >> iface >> destination && destination == "00000000") {
            return iface;
        }
    }
    return {};
}

std::string pick_wireless_interface() {
    const std::vector<std::string> interfaces = wireless_interfaces();
    if (interfaces.empty()) {
        return {};
    }
    const std::string uplink = default_route_interface();
    for (const auto& iface : interfaces) {
        if (iface != uplink) {
            return iface;
        }
    }
    return interfaces.front();
}

std::string pick_monitor_interface() {
    const std::vector<std::string> interfaces = wireless_interfaces();
    const std::string uplink = default_route_interface();
    std::string fallback;
    for (const auto& iface : interfaces) {
        if (iface == uplink) {
            continue;
        }
        // Prefer the base (managed) radio over an already-existing monitor
        // VIF, but still return a monitor VIF when nothing else exists.
        std::ifstream type_file(std::filesystem::path("/sys/class/net") / iface / "type");
        int type = 0;
        if (type_file >> type && (type == 801 || type == 803)) {
            if (fallback.empty()) {
                fallback = iface;
            }
            continue;
        }
        return iface;
    }
    return fallback;
}

std::string local_ipv4_cidr(const std::string& iface) {
    if (iface.empty()) {
        return {};
    }
    ifaddrs* addresses = nullptr;
    if (getifaddrs(&addresses) != 0 || addresses == nullptr) {
        return {};
    }
    std::string result;
    for (ifaddrs* entry = addresses; entry != nullptr; entry = entry->ifa_next) {
        if (!entry->ifa_addr || entry->ifa_addr->sa_family != AF_INET) {
            continue;
        }
        if (entry->ifa_name == nullptr || iface != entry->ifa_name) {
            continue;
        }
        const auto* addr = reinterpret_cast<const sockaddr_in*>(entry->ifa_addr);
        char ip[INET_ADDRSTRLEN]{};
        if (!inet_ntop(AF_INET, &addr->sin_addr, ip, sizeof(ip))) {
            continue;
        }
        int prefix = 0;
        uint32_t mask_host = 0xffffffffu;
        if (entry->ifa_netmask) {
            const auto* mask = reinterpret_cast<const sockaddr_in*>(entry->ifa_netmask);
            mask_host = ntohl(mask->sin_addr.s_addr);
            uint32_t bits = mask_host;
            while (prefix < 32 && (bits & (0x80000000u >> prefix)) != 0) {
                ++prefix;
            }
        }
        // Network address, not the host address: nmap/CIDR needs x.y.z.0/prefix.
        const uint32_t network_host = ntohl(addr->sin_addr.s_addr) & mask_host;
        in_addr network_addr{};
        network_addr.s_addr = htonl(network_host);
        char network_ip[INET_ADDRSTRLEN]{};
        if (!inet_ntop(AF_INET, &network_addr, network_ip, sizeof(network_ip))) {
            continue;
        }
        result = std::string(network_ip) + "/" + std::to_string(prefix);
        break;
    }
    freeifaddrs(addresses);
    return result;
}

std::string parse_phy_name(const std::string& link_target) {
    if (link_target.empty()) {
        return {};
    }
    const std::filesystem::path path(link_target);
    const std::string name = path.filename().string();
    return is_valid_phy_name(name) ? name : std::string();
}

bool is_valid_phy_name(const std::string& phy) {
    if (phy.size() < 4 || phy.size() > 16 || phy.rfind("phy", 0) != 0) {
        return false;
    }
    for (std::size_t index = 3; index < phy.size(); ++index) {
        if (!std::isdigit(static_cast<unsigned char>(phy[index]))) {
            return false;
        }
    }
    return true;
}

std::string wireless_phy_name(const std::string& iface) {
    if (!is_valid_interface_name(iface)) {
        return {};
    }
    const std::filesystem::path link = std::filesystem::path("/sys/class/net") / iface / "phy80211";
    std::error_code error;
    const std::filesystem::path resolved = std::filesystem::canonical(link, error);
    if (!error && !resolved.empty()) {
        return parse_phy_name(resolved.string());
    }
    error.clear();
    const std::filesystem::path target = std::filesystem::read_symlink(link, error);
    if (!error && !target.empty()) {
        return parse_phy_name(target.string());
    }
    return {};
}

std::string local_ipv4_address(const std::string& iface) {
    if (iface.empty()) {
        return {};
    }
    ifaddrs* addresses = nullptr;
    if (getifaddrs(&addresses) != 0 || addresses == nullptr) {
        return {};
    }
    std::string result;
    for (ifaddrs* entry = addresses; entry != nullptr; entry = entry->ifa_next) {
        if (!entry->ifa_addr || entry->ifa_addr->sa_family != AF_INET) {
            continue;
        }
        if (entry->ifa_name == nullptr || iface != entry->ifa_name) {
            continue;
        }
        const auto* addr = reinterpret_cast<const sockaddr_in*>(entry->ifa_addr);
        char ip[INET_ADDRSTRLEN]{};
        if (inet_ntop(AF_INET, &addr->sin_addr, ip, sizeof(ip))) {
            result = ip;
            break;
        }
    }
    freeifaddrs(addresses);
    return result;
}

std::string find_monitor_interface(const std::string& base) {
    std::error_code error;
    const std::filesystem::path root("/sys/class/net");
    if (!std::filesystem::is_directory(root, error)) {
        return {};
    }
    if (!base.empty() && is_valid_interface_name(base + "mon")) {
        const std::filesystem::path preferred = root / (base + "mon");
        if (std::filesystem::exists(preferred, error) && is_monitor_type(preferred)) {
            return base + "mon";
        }
    }
    std::string fallback;
    for (const auto& entry : std::filesystem::directory_iterator(root, error)) {
        if (error) {
            break;
        }
        if (!is_monitor_type(entry.path())) {
            continue;
        }
        const std::string name = entry.path().filename().string();
        if (base.empty() || name.rfind(base, 0) == 0 || name.rfind("mon", 0) == 0) {
            return name;
        }
        if (fallback.empty()) {
            fallback = name;
        }
    }
    return fallback;
}

} // namespace platform
