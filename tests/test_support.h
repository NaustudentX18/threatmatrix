/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace testing_support {

struct TestCase {
    const char* name;
    void (*run)();
};

std::vector<TestCase>& registry();

struct Registrar {
    Registrar(const char* name, void (*run)()) {
        registry().push_back(TestCase{name, run});
    }
};

void report_failure(const char* file, int line, const std::string& message);

// Enums are compared as integers so CHECK_EQ can print them.
template <typename T> auto printable(const T& value) {
    if constexpr (std::is_enum_v<T>) {
        return static_cast<long long>(value);
    }
    else {
        return value;
    }
}

} // namespace testing_support

#define TEST(name)                                                                                           \
    static void name();                                                                                      \
    static ::testing_support::Registrar registrar_##name(#name, name);                                       \
    static void name()

#define CHECK(condition)                                                                                     \
    do {                                                                                                     \
        if (!(condition)) {                                                                                  \
            ::testing_support::report_failure(__FILE__, __LINE__, #condition);                               \
        }                                                                                                    \
    } while (false)

#define CHECK_EQ(actual, expected)                                                                           \
    do {                                                                                                     \
        const auto& actual_value = (actual);                                                                 \
        const auto& expected_value = (expected);                                                             \
        if (!(actual_value == expected_value)) {                                                             \
            std::ostringstream message;                                                                      \
            message << #actual << " == " << #expected << " (got "                                            \
                    << ::testing_support::printable(actual_value) << ", expected "                           \
                    << ::testing_support::printable(expected_value) << ")";                                  \
            ::testing_support::report_failure(__FILE__, __LINE__, message.str());                            \
        }                                                                                                    \
    } while (false)
