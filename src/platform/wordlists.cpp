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

} // namespace platform
