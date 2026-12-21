/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "payload_manifest.h"

#include <algorithm>
#include <cstdlib>
#include <sstream>

namespace model {
namespace {

std::vector<std::string> split_pipe(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (start <= line.size()) {
        const std::size_t sep = line.find('|', start);
        if (sep == std::string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, sep - start));
        start = sep + 1;
    }
    return fields;
}

} // namespace

PayloadManifest parse_payload_manifest(const std::string& text) {
    PayloadManifest manifest;
    std::istringstream stream(text);
    std::string line;
    while (std::getline(stream, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }
        const auto first = line.find_first_not_of(" \t");
        if (first == std::string::npos || line[first] == '#') {
            continue;
        }
        const std::size_t equals = line.find('=', first);
        if (equals == std::string::npos) {
            continue;
        }
        const std::string key = line.substr(first, equals - first);
        const std::string value = line.substr(equals + 1);
        if (key == "description") {
            manifest.description = value;
        }
        else if (key == "needs_root") {
            manifest.needs_root = value == "1" || value == "true" || value == "yes";
        }
        else if (key == "schedule_seconds") {
            manifest.schedule_seconds = std::max(0, std::atoi(value.c_str()));
        }
        else if (key == "enabled") {
            manifest.enabled = value == "1" || value == "true" || value == "yes";
        }
        else if (key == "argument") {
            const auto fields = split_pipe(value);
            if (!fields.empty() && !fields[0].empty()) {
                PayloadArg arg;
                arg.name = fields[0];
                arg.label = fields.size() > 1 ? fields[1] : fields[0];
                if (arg.label.empty()) {
                    arg.label = arg.name;
                }
                arg.default_value = fields.size() > 2 ? fields[2] : "";
                arg.required =
                    fields.size() > 3 && (fields[3] == "1" || fields[3] == "true" || fields[3] == "yes");
                manifest.args.push_back(std::move(arg));
            }
        }
    }
    manifest.valid = true;
    return manifest;
}

std::string format_payload_manifest(const PayloadManifest& manifest) {
    std::ostringstream out;
    out << "# Threat Matrix payload manifest\n";
    out << "description=" << manifest.description << "\n";
    out << "needs_root=" << (manifest.needs_root ? 1 : 0) << "\n";
    out << "schedule_seconds=" << manifest.schedule_seconds << "\n";
    out << "enabled=" << (manifest.enabled ? 1 : 0) << "\n";
    for (const auto& arg : manifest.args) {
        out << "argument=" << arg.name << "|" << arg.label << "|" << arg.default_value << "|"
            << (arg.required ? 1 : 0) << "\n";
    }
    return out.str();
}

bool build_payload_argv(const std::string& script_path,
                        const PayloadManifest& manifest,
                        const std::map<std::string, std::string>& values,
                        std::vector<std::string>* argv,
                        std::string* error) {
    if (script_path.empty() || argv == nullptr) {
        if (error) {
            *error = "missing script";
        }
        return false;
    }
    argv->clear();
    argv->push_back(script_path);
    for (const auto& arg : manifest.args) {
        std::string value;
        const auto it = values.find(arg.name);
        if (it != values.end() && !it->second.empty()) {
            value = it->second;
        }
        else {
            value = arg.default_value;
        }
        if (value.empty() && arg.required) {
            if (error) {
                *error = "missing required argument: " + arg.name;
            }
            return false;
        }
        if (!value.empty()) {
            argv->push_back(value);
        }
    }
    return true;
}

bool payload_is_due(int schedule_seconds, long long last_run, long long now) {
    if (schedule_seconds <= 0 || now < 0) {
        return false;
    }
    if (last_run <= 0) {
        return true;
    }
    return now - last_run >= schedule_seconds;
}

} // namespace model
