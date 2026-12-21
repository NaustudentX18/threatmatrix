/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "report_format.h"

#include <sstream>

namespace model {
namespace {

std::string html_escape(const std::string& value) {
    std::string out;
    for (char ch : value) {
        switch (ch) {
        case '&':
            out += "&amp;";
            break;
        case '<':
            out += "&lt;";
            break;
        case '>':
            out += "&gt;";
            break;
        case '"':
            out += "&quot;";
            break;
        case '\'':
            out += "&#39;";
            break;
        default:
            out += ch;
            break;
        }
    }
    return out;
}

std::string json_escape(const std::string& value) {
    std::string out;
    for (char ch : value) {
        switch (ch) {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        case '\t':
            out += "\\t";
            break;
        default:
            out += ch;
            break;
        }
    }
    return out;
}

} // namespace

std::string format_report_markdown(const ReportEngagement& engagement,
                                   const std::vector<ReportFile>& files,
                                   const std::string& generated_at) {
    std::ostringstream out;
    out << "# Threat Matrix engagement report\n\n";
    out << "- Engagement: " << (engagement.name.empty() ? "(unnamed)" : engagement.name) << "\n";
    out << "- Operator: " << (engagement.operator_name.empty() ? "(not set)" : engagement.operator_name)
        << "\n";
    out << "- Scope: " << (engagement.scope.empty() ? "(not set)" : engagement.scope) << "\n";
    out << "- Authorization: "
        << (engagement.authorization_note.empty() ? "(not recorded)" : engagement.authorization_note) << "\n";
    out << "- Created: " << (engagement.created_at.empty() ? "-" : engagement.created_at) << "\n";
    out << "- Generated: " << generated_at << "\n\n";
    out << "## Evidence files\n\n";
    out << "| File | Bytes | SHA-256 |\n| --- | --- | --- |\n";
    for (const auto& file : files) {
        out << "| " << file.path << " | " << file.bytes << " | `" << file.sha256 << "` |\n";
    }
    if (files.empty()) {
        out << "| (none) | 0 | - |\n";
    }
    return out.str();
}

std::string format_report_html(const ReportEngagement& engagement,
                               const std::vector<ReportFile>& files,
                               const std::string& generated_at) {
    std::ostringstream out;
    out << "<!doctype html>\n<html><head><meta charset=\"utf-8\"><title>Threat Matrix report</title>\n"
           "<style>body{font-family:sans-serif;background:#130133;color:#f4eeff;padding:24px}"
           "table{border-collapse:collapse;width:100%}td,th{border:1px solid "
           "#3d2270;padding:6px;text-align:left}"
           "code{color:#7df9ff}</style></head><body>\n";
    out << "<h1>Threat Matrix engagement report</h1>\n<ul>\n";
    out << "<li>Engagement: " << html_escape(engagement.name.empty() ? "(unnamed)" : engagement.name)
        << "</li>\n";
    out << "<li>Operator: "
        << html_escape(engagement.operator_name.empty() ? "(not set)" : engagement.operator_name)
        << "</li>\n";
    out << "<li>Scope: " << html_escape(engagement.scope.empty() ? "(not set)" : engagement.scope)
        << "</li>\n";
    out << "<li>Authorization: "
        << html_escape(engagement.authorization_note.empty() ? "(not recorded)"
                                                             : engagement.authorization_note)
        << "</li>\n";
    out << "<li>Created: " << html_escape(engagement.created_at.empty() ? "-" : engagement.created_at)
        << "</li>\n";
    out << "<li>Generated: " << html_escape(generated_at) << "</li>\n</ul>\n";
    out << "<h2>Evidence files</h2>\n<table><tr><th>File</th><th>Bytes</th><th>SHA-256</th></tr>\n";
    for (const auto& file : files) {
        out << "<tr><td>" << html_escape(file.path) << "</td><td>" << file.bytes << "</td><td><code>"
            << html_escape(file.sha256) << "</code></td></tr>\n";
    }
    if (files.empty()) {
        out << "<tr><td>(none)</td><td>0</td><td>-</td></tr>\n";
    }
    out << "</table>\n</body></html>\n";
    return out.str();
}

std::string format_report_json(const ReportEngagement& engagement,
                               const std::vector<ReportFile>& files,
                               const std::string& generated_at) {
    std::ostringstream out;
    out << "{\n  \"generated_at\": \"" << json_escape(generated_at) << "\",\n";
    out << "  \"engagement\": {\n";
    out << "    \"name\": \"" << json_escape(engagement.name) << "\",\n";
    out << "    \"operator\": \"" << json_escape(engagement.operator_name) << "\",\n";
    out << "    \"scope\": \"" << json_escape(engagement.scope) << "\",\n";
    out << "    \"authorization\": \"" << json_escape(engagement.authorization_note) << "\",\n";
    out << "    \"created_at\": \"" << json_escape(engagement.created_at) << "\"\n  },\n";
    out << "  \"files\": [\n";
    for (std::size_t i = 0; i < files.size(); ++i) {
        const auto& file = files[i];
        out << "    {\"path\": \"" << json_escape(file.path) << "\", \"bytes\": " << file.bytes
            << ", \"sha256\": \"" << json_escape(file.sha256) << "\"}" << (i + 1 < files.size() ? "," : "")
            << "\n";
    }
    out << "  ]\n}\n";
    return out.str();
}

} // namespace model
