/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "test_support.h"

#include <cstdio>

namespace testing_support {
namespace {

int g_failures = 0;

} // namespace

std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

void report_failure(const char* file, int line, const std::string& message) {
    ++g_failures;
    std::printf("  FAIL %s:%d: %s\n", file, line, message.c_str());
}

} // namespace testing_support

int main() {
    int failed_cases = 0;
    for (const auto& test_case : testing_support::registry()) {
        const int before = testing_support::g_failures;
        test_case.run();
        const bool passed = testing_support::g_failures == before;
        std::printf("%s %s\n", passed ? "ok  " : "FAIL", test_case.name);
        if (!passed) {
            ++failed_cases;
        }
    }

    std::printf("%zu tests, %d failed\n", testing_support::registry().size(), failed_cases);
    return failed_cases == 0 ? 0 : 1;
}
