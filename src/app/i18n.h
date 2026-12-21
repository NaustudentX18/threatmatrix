/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "../model/settings.h"

#include <string>

namespace app {
namespace i18n {

// Sets the active UI language. Language::System resolves from LC_ALL/LANG
// (ja* -> Japanese, zh* -> Simplified Chinese, otherwise English).
void set_language(model::Language language);
model::Language active_language();
model::Language resolve_language(model::Language language);
void reset_for_tests();

// Translates a known English UI string; unknown strings pass through unchanged.
std::string tr(const std::string& english);
std::string tr(const char* english);

// Localized label for the language selector value, or the native name for a
// specific language choice.
std::string language_label(model::Language language);
model::Language cycle_language(model::Language current, int direction);

} // namespace i18n
} // namespace app
