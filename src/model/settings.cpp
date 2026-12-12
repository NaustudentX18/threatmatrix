/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings.h"

#include <algorithm>
#include <array>

namespace model {
namespace {

constexpr std::array<int32_t, 7> kScreenTimeouts = {0, 15, 30, 60, 120, 300, 600};
constexpr std::array<int32_t, 4> kRotations = {0, 90, 180, 270};

} // namespace

bool is_supported_screen_timeout(int32_t seconds) {
    return std::find(kScreenTimeouts.begin(), kScreenTimeouts.end(), seconds) != kScreenTimeouts.end();
}

bool is_supported_rotation(int32_t degrees) {
    return std::find(kRotations.begin(), kRotations.end(), degrees) != kRotations.end();
}

const char* language_id(Language language) {
    switch (language) {
    case Language::System:
        return "system";
    case Language::English:
        return "en";
    case Language::Japanese:
        return "ja";
    case Language::SimplifiedChinese:
        return "zh_CN";
    }
    return "system";
}

Language language_from_id(const std::string& id, Language fallback) {
    if (id == "system") {
        return Language::System;
    }
    if (id == "en") {
        return Language::English;
    }
    if (id == "ja") {
        return Language::Japanese;
    }
    if (id == "zh_CN" || id == "zh-CN" || id == "zh") {
        return Language::SimplifiedChinese;
    }
    return fallback;
}

} // namespace model
