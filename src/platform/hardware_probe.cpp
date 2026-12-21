/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "hardware_probe.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <unistd.h>

namespace platform {
namespace {

constexpr std::uintmax_t kMaxProbeFileSize = 8192;
constexpr int kMaxProbeDepth = 2;

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

bool is_serial_name(const std::string& name) {
    static const char* const kPrefixes[] = {"ttyS", "ttyAMA", "ttyUSB", "ttyACM", "ttyGS", "gps"};
    for (const char* prefix : kPrefixes) {
        const std::string p(prefix);
        if (name.rfind(p, 0) == 0 && name.size() > p.size()) {
            return true;
        }
    }
    return false;
}

std::string read_small_file(const std::filesystem::path& path) {
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error)) {
        return {};
    }
    const std::uintmax_t size = std::filesystem::file_size(path, error);
    if (error || size == 0 || size > kMaxProbeFileSize) {
        return {};
    }
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        return {};
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

bool contains_any_token(const std::string& text, const std::vector<std::string>& tokens) {
    const std::string lowered = lowercase(text);
    for (const auto& token : tokens) {
        if (!token.empty() && lowered.find(lowercase(token)) != std::string::npos) {
            return true;
        }
    }
    return false;
}

std::string scan_tree(const std::filesystem::path& root, const std::vector<std::string>& tokens, int depth) {
    std::error_code error;
    if (!std::filesystem::exists(root, error)) {
        return {};
    }
    if (std::filesystem::is_regular_file(root, error)) {
        const std::string content = read_small_file(root);
        if (!content.empty() && contains_any_token(content, tokens)) {
            return root.string();
        }
        return {};
    }
    if (!std::filesystem::is_directory(root, error) || depth > kMaxProbeDepth) {
        return {};
    }
    for (const auto& entry : std::filesystem::directory_iterator(root, error)) {
        if (error) {
            break;
        }
        const std::string matched = scan_tree(entry.path(), tokens, depth + 1);
        if (!matched.empty()) {
            return matched;
        }
    }
    return {};
}

} // namespace

std::vector<std::string> list_serial_ports(const std::string& dev_root) {
    std::vector<std::string> ports;
    std::error_code error;
    const std::filesystem::path root(dev_root);
    if (!std::filesystem::is_directory(root, error)) {
        return ports;
    }
    for (const auto& entry : std::filesystem::directory_iterator(root, error)) {
        if (error) {
            break;
        }
        const std::string name = entry.path().filename().string();
        if (is_serial_name(name) && std::filesystem::exists(entry.path(), error)) {
            ports.push_back(entry.path().string());
        }
    }
    std::sort(ports.begin(), ports.end());
    return ports;
}

std::string find_hardware_token(const std::vector<std::string>& roots,
                                const std::vector<std::string>& tokens) {
    for (const auto& root : roots) {
        if (root.empty()) {
            continue;
        }
        const std::string matched = scan_tree(std::filesystem::path(root), tokens, 0);
        if (!matched.empty()) {
            return matched;
        }
    }
    return {};
}

bool gpsd_socket_present() {
    return ::access("/run/gpsd.sock", F_OK) == 0 || ::access("/var/run/gpsd.sock", F_OK) == 0;
}

} // namespace platform
