/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "user_scripts.h"

#include "paths.h"

#include <algorithm>
#include <cstdlib>

#include <unistd.h>

#include <filesystem>

namespace platform {

std::string user_scripts_dir() {
    const char* env = std::getenv("THREATMATRIX_SCRIPTS");
    if (env != nullptr && env[0] != '\0') {
        return env;
    }
    return (std::filesystem::path(data_root()) / "scripts").string();
}

std::vector<std::string> scan_user_scripts(const std::string& dir) {
    std::vector<std::string> executables;
    std::error_code error;
    if (!std::filesystem::is_directory(dir, error)) {
        return executables;
    }
    for (const auto& entry : std::filesystem::directory_iterator(dir, error)) {
        if (error) {
            break;
        }
        if (!entry.is_regular_file(error) || error) {
            continue;
        }
        if (::access(entry.path().c_str(), X_OK) == 0) {
            executables.push_back(entry.path().string());
        }
    }
    std::sort(executables.begin(), executables.end());
    return executables;
}

} // namespace platform
