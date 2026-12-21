/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "../model/payload_manifest.h"

#include <string>
#include <vector>

namespace platform {

struct AutomationConfig {
    bool enabled{false};
    std::string webhook_url;
};

std::string automation_config_path();
AutomationConfig load_automation_config();
bool save_automation_config(const AutomationConfig& config, std::string* error = nullptr);

// Sidecar manifest for a user script: <script>.meta
std::string payload_manifest_path(const std::string& script_path);
model::PayloadManifest load_payload_manifest(const std::string& script_path);
bool save_payload_manifest(const std::string& script_path,
                           const model::PayloadManifest& manifest,
                           std::string* error = nullptr);

// Checks scheduled payloads and spawns due ones detached with their output in
// loot/payloads/. Intended to be called from an LVGL timer every few seconds.
void run_due_scheduled_payloads();

// Sends a webhook notification with the configured URL (curl, bounded 8 s).
bool send_webhook(const std::string& message, std::string* error = nullptr);

} // namespace platform
