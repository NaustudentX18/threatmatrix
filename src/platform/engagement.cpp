/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "engagement.h"

#include "loot.h"
#include "paths.h"

#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>

#include <sys/stat.h>

namespace platform {
namespace {

std::string utc_now() {
    const std::time_t now = std::time(nullptr);
    std::tm utc{};
    gmtime_r(&now, &utc);
    char buffer[32]{};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &utc);
    return buffer;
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

std::string json_field(const std::string& text, const char* key) {
    const std::string needle = std::string("\"") + key + "\"";
    std::size_t pos = text.find(needle);
    if (pos == std::string::npos) {
        return {};
    }
    pos = text.find(':', pos + needle.size());
    if (pos == std::string::npos) {
        return {};
    }
    ++pos;
    while (pos < text.size() &&
           (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\n' || text[pos] == '\r')) {
        ++pos;
    }
    if (pos >= text.size() || text[pos] != '"') {
        return {};
    }
    ++pos;
    std::string out;
    while (pos < text.size()) {
        const char ch = text[pos++];
        if (ch == '\\' && pos < text.size()) {
            const char escaped = text[pos++];
            if (escaped == 'n') {
                out += '\n';
            }
            else if (escaped == 'r') {
                out += '\r';
            }
            else if (escaped == 't') {
                out += '\t';
            }
            else {
                out += escaped;
            }
        }
        else if (ch == '"') {
            break;
        }
        else {
            out += ch;
        }
    }
    return out;
}

} // namespace

std::string engagement_path() {
    return (std::filesystem::path(loot_root()) / "engagement.json").string();
}

model::ReportEngagement load_engagement() {
    model::ReportEngagement engagement;
    std::ifstream input(engagement_path());
    if (!input) {
        return engagement;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    const std::string text = buffer.str();
    engagement.name = json_field(text, "name");
    engagement.operator_name = json_field(text, "operator");
    engagement.scope = json_field(text, "scope");
    engagement.authorization_note = json_field(text, "authorization");
    engagement.created_at = json_field(text, "created_at");
    return engagement;
}

bool save_engagement(const model::ReportEngagement& engagement, std::string* error) {
    model::ReportEngagement next = engagement;
    if (next.created_at.empty()) {
        next.created_at = utc_now();
    }
    std::ostringstream json;
    json << "{\n"
         << "  \"name\": \"" << json_escape(next.name) << "\",\n"
         << "  \"operator\": \"" << json_escape(next.operator_name) << "\",\n"
         << "  \"scope\": \"" << json_escape(next.scope) << "\",\n"
         << "  \"authorization\": \"" << json_escape(next.authorization_note) << "\",\n"
         << "  \"created_at\": \"" << json_escape(next.created_at) << "\"\n"
         << "}\n";
    return write_loot_text(engagement_path(), json.str(), error);
}

void append_timeline(const std::string& event, const std::string& detail) {
    std::string error;
    const std::string root = loot_root();
    if (!ensure_directory(root, error)) {
        return;
    }
    const std::filesystem::path path = std::filesystem::path(root) / "timeline.jsonl";
    std::ofstream output(path, std::ios::binary | std::ios::app);
    if (!output) {
        return;
    }
    output << "{\"ts\":\"" << utc_now() << "\",\"event\":\"" << json_escape(event) << "\",\"detail\":\""
           << json_escape(detail) << "\"}\n";
    output.close();
    ::chmod(path.c_str(), 0600);
}

} // namespace platform
