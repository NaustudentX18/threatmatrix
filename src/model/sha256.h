/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <string>

namespace model {

// Lower-case hex SHA-256 of `input` (for salted PIN hashing, tests use FIPS vectors).
std::string sha256_hex(const std::string& input);

} // namespace model
