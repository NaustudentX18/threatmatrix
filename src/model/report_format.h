/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace model {

struct ReportEngagement {
    std::string name;
    std::string operator_name;
    std::string scope;
    std::string authorization_note;
    std::string created_at;
};

struct ReportFile {
    std::string path;
    std::uint64_t bytes{0};
    std::string sha256;
};

std::string format_report_markdown(const ReportEngagement& engagement,
                                   const std::vector<ReportFile>& files,
                                   const std::string& generated_at);
std::string format_report_html(const ReportEngagement& engagement,
                               const std::vector<ReportFile>& files,
                               const std::string& generated_at);
std::string format_report_json(const ReportEngagement& engagement,
                               const std::vector<ReportFile>& files,
                               const std::string& generated_at);

} // namespace model
