/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <map>
#include <string>
#include <vector>

namespace model {

struct PayloadArg {
    std::string name;
    std::string label;
    std::string default_value;
    bool required{false};
};

struct PayloadManifest {
    std::string description;
    bool needs_root{false};
    int schedule_seconds{0};
    bool enabled{false};
    std::vector<PayloadArg> args;
    bool valid{false};
};

// Sidecar manifest format (one key=value per line):
//   description=...
//   argument=name|label|default|required(0/1)
//   needs_root=0|1
//   schedule_seconds=N
//   enabled=0|1
PayloadManifest parse_payload_manifest(const std::string& text);
std::string format_payload_manifest(const PayloadManifest& manifest);

// Builds argv for the script (script path plus argument values in manifest
// order, falling back to defaults). Fails when a required argument is empty.
bool build_payload_argv(const std::string& script_path,
                        const PayloadManifest& manifest,
                        const std::map<std::string, std::string>& values,
                        std::vector<std::string>* argv,
                        std::string* error = nullptr);

// Pure scheduling predicate: true when a payload with `schedule_seconds`
// should run at `now` given `last_run` (0 = never).
bool payload_is_due(int schedule_seconds, long long last_run, long long now);

} // namespace model
