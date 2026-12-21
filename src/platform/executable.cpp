/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "executable.h"

#include <cstdlib>

#include <unistd.h>

namespace platform {
namespace {

bool is_executable(const std::string& path) {
    return ::access(path.c_str(), X_OK) == 0;
}

} // namespace

std::string find_executable(const std::string& name) {
    if (name.empty()) {
        return {};
    }
    if (name.find('/') != std::string::npos) {
        return is_executable(name) ? name : std::string();
    }

    const char* path_env = std::getenv("PATH");
    const std::string paths = path_env != nullptr ? path_env : "";
    const auto search = [&](const std::string& dirs) -> std::string {
        std::size_t start = 0;
        while (start <= dirs.size()) {
            std::size_t end = dirs.find(':', start);
            if (end == std::string::npos) {
                end = dirs.size();
            }
            std::string dir = dirs.substr(start, end - start);
            if (dir.empty()) {
                dir = ".";
            }
            const std::string candidate = dir + "/" + name;
            if (is_executable(candidate)) {
                return candidate;
            }
            if (end == dirs.size()) {
                break;
            }
            start = end + 1;
        }
        return {};
    };

    if (std::string found = search(paths); !found.empty()) {
        return found;
    }
    // Fallback for user services whose PATH omits the system sbin dirs.
    return search("/usr/local/sbin:/usr/sbin:/sbin");
}

} // namespace platform
