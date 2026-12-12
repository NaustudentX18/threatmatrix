/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "paths.h"

#include <cstdlib>
#include <filesystem>

#ifndef APP_CONFIG_FILE
#define APP_CONFIG_FILE "threatmatrix.conf"
#endif

namespace platform {
namespace {

std::string env_or_empty(const char* name) {
    const char* value = std::getenv(name);
    return value ? value : "";
}

std::string absolute_env_path(const char* name) {
    const std::string value = env_or_empty(name);
    if (value.empty() || value.front() != '/') {
        return {};
    }
    return value;
}

} // namespace

std::string config_file_path() {
#if USE_DESKTOP
    return APP_CONFIG_FILE;
#else
    const std::string xdg_config = absolute_env_path("XDG_CONFIG_HOME");
    if (!xdg_config.empty()) {
        return (std::filesystem::path(xdg_config) / "threatmatrix" / "threatmatrix.conf").string();
    }
    const std::string home = absolute_env_path("HOME");
    if (!home.empty()) {
        return (std::filesystem::path(home) / ".config" / "threatmatrix" / "threatmatrix.conf").string();
    }
    return APP_CONFIG_FILE;
#endif
}

std::string data_root() {
    const std::string xdg_data = absolute_env_path("XDG_DATA_HOME");
    if (!xdg_data.empty()) {
        return (std::filesystem::path(xdg_data) / "threatmatrix").string();
    }
    const std::string home = absolute_env_path("HOME");
    if (!home.empty()) {
        return (std::filesystem::path(home) / ".local" / "share" / "threatmatrix").string();
    }
    return "/tmp/threatmatrix";
}

bool ensure_directory(const std::string& path, std::string& error) {
    error.clear();
    std::error_code filesystem_error;
    std::filesystem::create_directories(path, filesystem_error);
    if (filesystem_error) {
        error = filesystem_error.message();
        return false;
    }
    if (!std::filesystem::is_directory(path, filesystem_error)) {
        error = "not a directory";
        return false;
    }
    return true;
}

} // namespace platform
