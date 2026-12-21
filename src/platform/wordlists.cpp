/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "wordlists.h"

#include "paths.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>

namespace platform {
namespace {

bool usable_wordlist(const std::string& path) {
    if (path.empty()) {
        return false;
    }
    std::error_code error;
    return std::filesystem::is_regular_file(path, error) && !error;
}

} // namespace

std::string find_wordlist() {
    if (const char* env = std::getenv("THREATMATRIX_WORDLIST"); env != nullptr && env[0] != '\0') {
        const std::string path = env;
        if (usable_wordlist(path)) {
            return path;
        }
    }
    const std::string candidates[] = {
        data_root() + "/wordlists/rockyou.txt",
        "/usr/share/wordlists/rockyou.txt.gz",
        "/usr/share/wordlists/rockyou.txt",
    };
    for (const std::string& candidate : candidates) {
        if (usable_wordlist(candidate)) {
            return candidate;
        }
    }
    return {};
}

bool wordlist_available() {
    return !find_wordlist().empty();
}

std::string download_wordlist() {
    std::string error;
    const std::string dir = data_root() + "/wordlists";
    if (!ensure_directory(dir, error)) {
        return {};
    }
    const std::string final_path = dir + "/rockyou.txt";
    if (usable_wordlist(final_path)) {
        return final_path;
    }
    const std::string part = final_path + ".part";
    // Bounded download: 300s wall clock, 60s connect, no retries beyond curl's.
    const std::string command =
        "curl -sfL --max-time 300 --connect-timeout 60 -o '" + part +
        "' 'https://github.com/brannondorsey/naive-hashcat/releases/download/data/rockyou.txt' && " +
        "mv '" + part + "' '" + final_path + "'";
    const int status = std::system(command.c_str());
    if (status != 0 || !usable_wordlist(final_path)) {
        std::remove(part.c_str());
        return {};
    }
    return final_path;
}

} // namespace platform
