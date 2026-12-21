/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "../model/report_format.h"

#include <string>

namespace platform {

// Engagement metadata stored at <loot root>/engagement.json. Empty defaults
// when the file does not exist yet.
std::string engagement_path();
model::ReportEngagement load_engagement();
bool save_engagement(const model::ReportEngagement& engagement, std::string* error = nullptr);

// Appends one JSONL event to <loot root>/timeline.jsonl (0600).
void append_timeline(const std::string& event, const std::string& detail);

} // namespace platform
