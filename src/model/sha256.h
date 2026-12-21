/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace model {

// Lower-case hex SHA-256 of `input` (for salted PIN hashing, tests use FIPS vectors).
std::string sha256_hex(const std::string& input);

// Streaming SHA-256 for large files (captures, pcap): hashes the file in
// fixed-size chunks so a multi-hundred-MB artifact is never loaded into RAM.
// Returns an empty string when the file cannot be opened.
std::string sha256_file_hex(const std::string& path);

} // namespace model
