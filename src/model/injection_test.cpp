/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "injection_test.h"

namespace model {

bool parse_aireplay_injection_ok(const std::string& output) {
    // "Injection is working!" vs "Injection is NOT working!"
    if (output.find("Injection is NOT working") != std::string::npos) {
        return false;
    }
    return output.find("Injection is working!") != std::string::npos;
}

} // namespace model
