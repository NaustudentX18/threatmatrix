/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "nmap_hosts.h"

#include <algorithm>
#include <cctype>
#include <string_view>
#include <vector>

namespace model {
namespace {

bool is_ipv4(const std::string& text) {
    int parts = 0;
    size_t pos = 0;
    while (pos <= text.size()) {
        const size_t dot = text.find('.', pos);
        const std::string_view part =
            (dot == std::string::npos) ? std::string_view(text).substr(pos)
                                       : std::string_view(text).substr(pos, dot - pos);
        if (part.empty() || part.size() > 3) {
            return false;
        }
        for (char c : part) {
            if (!std::isdigit(static_cast<unsigned char>(c))) {
                return false;
            }
        }
        const int value = std::stoi(std::string(part));
        if (value < 0 || value > 255) {
            return false;
        }
        ++parts;
        if (dot == std::string::npos) {
            break;
        }
        pos = dot + 1;
    }
    return parts == 4;
}

} // namespace

std::vector<NmapHost> parse_nmap_ping(const std::string& output) {
    std::vector<NmapHost> result;
    NmapHost* current = nullptr;

    size_t pos = 0;
    while (pos <= output.size()) {
        const size_t newline = output.find('\n', pos);
        std::string line = (newline == std::string::npos) ? output.substr(pos)
                                                          : output.substr(pos, newline - pos);
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }
        const bool is_last = (newline == std::string::npos);

        const size_t report = line.find("Nmap scan report for ");
        if (report != std::string::npos) {
            std::string rest = line.substr(report + 21);
            // Trim leading whitespace.
            size_t start = rest.find_first_not_of(" \t");
            if (start != std::string::npos) {
                rest = rest.substr(start);
            }
            std::string ip;
            const size_t open = rest.find('(');
            const size_t close = rest.find(')');
            if (open != std::string::npos && close != std::string::npos && close > open) {
                ip = rest.substr(open + 1, close - open - 1);
            }
            else {
                // No parentheses: the last token is the address.
                const size_t last_space = rest.find_last_of(" \t");
                ip = (last_space == std::string::npos) ? rest : rest.substr(last_space + 1);
            }
            if (is_ipv4(ip)) {
                // Deduplicate by IP, preserving first-seen order.
                const auto existing = std::find_if(result.begin(), result.end(),
                                                   [&ip](const NmapHost& host) { return host.ip == ip; });
                if (existing == result.end()) {
                    result.push_back(NmapHost{ip, {}, {}});
                    current = &result.back();
                }
                else {
                    current = &*existing;
                }
            }
            else {
                current = nullptr;
            }
        }
        else if (current != nullptr) {
            const size_t mac_at = line.find("MAC Address: ");
            if (mac_at != std::string::npos) {
                std::string rest = line.substr(mac_at + 13);
                const size_t open = rest.find('(');
                std::string mac;
                std::string vendor;
                if (open != std::string::npos) {
                    mac = rest.substr(0, open);
                    const size_t close = rest.find(')');
                    if (close != std::string::npos && close > open) {
                        vendor = rest.substr(open + 1, close - open - 1);
                    }
                }
                else {
                    mac = rest;
                }
                // Trim trailing whitespace on mac/vendor.
                while (!mac.empty() && std::isspace(static_cast<unsigned char>(mac.back()))) {
                    mac.pop_back();
                }
                current->mac = mac;
                current->vendor = vendor;
            }
        }

        if (is_last) {
            break;
        }
        pos = newline + 1;
    }
    return result;
}

} // namespace model