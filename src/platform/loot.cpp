/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "loot.h"

#include "paths.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>

#include <sys/stat.h>
#include <unistd.h>

namespace platform {
namespace {

std::string padded(int value, int width) {
    char buffer[16]{};
    std::snprintf(buffer, sizeof(buffer), "%0*d", width, value);
    return buffer;
}

} // namespace

std::string loot_root() {
    if (const char* env = std::getenv("THREATMATRIX_LOOT"); env != nullptr && env[0] != '\0') {
        return env;
    }
    return (std::filesystem::path(data_root()) / "loot").string();
}

std::string ensure_loot_dir(const std::string& category) {
    std::error_code error;
    const std::filesystem::path dir =
        category.empty() ? std::filesystem::path(loot_root()) : std::filesystem::path(loot_root()) / category;
    std::filesystem::create_directories(dir, error);
    if (error || !std::filesystem::is_directory(dir, error)) {
        return {};
    }
    ::chmod(dir.c_str(), 0700);
    return dir.string();
}

std::string new_loot_prefix(const std::string& category, const std::string& name) {
    const std::string dir = ensure_loot_dir(category);
    if (dir.empty()) {
        return {};
    }
    const auto now = std::chrono::system_clock::now();
    const std::time_t timestamp = std::chrono::system_clock::to_time_t(now);
    const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    std::tm local{};
    localtime_r(&timestamp, &local);
    const std::string stamp = std::to_string(local.tm_year + 1900) + padded(local.tm_mon + 1, 2) +
                              padded(local.tm_mday, 2) + "_" + padded(local.tm_hour, 2) +
                              padded(local.tm_min, 2) + padded(local.tm_sec, 2) + "_" +
                              padded(static_cast<int>(millis.count()), 3);
    return dir + "/" + name + "_" + stamp + "_" + std::to_string(static_cast<int>(::getpid()));
}

std::string new_loot_path(const std::string& category, const std::string& name,
                          const std::string& extension) {
    const std::string prefix = new_loot_prefix(category, name);
    return prefix.empty() ? std::string() : prefix + extension;
}

std::string export_loot(const std::string& dest) {
    if (dest.empty()) {
        return {};
    }
    const std::string source = loot_root();
    std::error_code error;
    if (!std::filesystem::is_directory(source, error)) {
        return {};
    }
    // Mirror the loot tree under <dest>/threatmatrix-loot. copy_options
    // overwrite_existing so a repeated export refreshes the copy.
    const std::filesystem::path target = std::filesystem::path(dest) / "threatmatrix-loot";
    std::error_code copy_error;
    std::filesystem::copy(source,
                          target,
                          std::filesystem::copy_options::recursive | std::filesystem::copy_options::overwrite_existing,
                          copy_error);
    if (copy_error || !std::filesystem::is_directory(target, copy_error)) {
        return {};
    }
    return target.string();
}

bool write_loot_text(const std::string& path, const std::string& content, std::string* error) {
    if (path.empty()) {
        if (error) {
            *error = "empty path";
        }
        return false;
    }
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    if (!stream) {
        if (error) {
            *error = "cannot open " + path;
        }
        return false;
    }
    stream.write(content.data(), static_cast<std::streamsize>(content.size()));
    stream.close();
    if (!stream) {
        if (error) {
            *error = "write failed " + path;
        }
        return false;
    }
    ::chmod(path.c_str(), 0600);
    return true;
}

} // namespace platform
