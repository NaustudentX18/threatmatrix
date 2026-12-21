/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "scheduler.h"

#include "executable.h"
#include "loot.h"
#include "paths.h"
#include "user_scripts.h"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

namespace platform {
namespace {

std::string utc_stamp() {
    const std::time_t now = std::time(nullptr);
    std::tm utc{};
    gmtime_r(&now, &utc);
    char buffer[32]{};
    std::strftime(buffer, sizeof(buffer), "%Y%m%d_%H%M%S", &utc);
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
        default:
            out += ch;
            break;
        }
    }
    return out;
}

std::string extract_string(const std::string& text, const char* key) {
    const std::string needle = std::string("\"") + key + "\"";
    std::size_t pos = text.find(needle);
    if (pos == std::string::npos) {
        return {};
    }
    pos = text.find(':', pos + needle.size());
    if (pos == std::string::npos) {
        return {};
    }
    pos = text.find('"', pos + 1);
    if (pos == std::string::npos) {
        return {};
    }
    ++pos;
    std::string out;
    while (pos < text.size()) {
        const char ch = text[pos++];
        if (ch == '\\' && pos < text.size()) {
            out += text[pos++];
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

bool extract_bool(const std::string& text, const char* key, bool fallback) {
    const std::string needle = std::string("\"") + key + "\"";
    const std::size_t pos = text.find(needle);
    if (pos == std::string::npos) {
        return fallback;
    }
    const std::size_t colon = text.find(':', pos + needle.size());
    if (colon == std::string::npos) {
        return fallback;
    }
    return text.find("true", colon) == colon + 1 + text.substr(colon + 1).find_first_not_of(" \t");
}

std::string schedule_state_path() {
    return (std::filesystem::path(data_root()) / "schedule_state.tsv").string();
}

std::map<std::string, long long> load_schedule_state() {
    std::map<std::string, long long> state;
    std::ifstream input(schedule_state_path());
    std::string line;
    while (std::getline(input, line)) {
        const std::size_t tab = line.rfind('\t');
        if (tab == std::string::npos) {
            continue;
        }
        state[line.substr(0, tab)] = std::atoll(line.substr(tab + 1).c_str());
    }
    return state;
}

void save_schedule_state(const std::map<std::string, long long>& state) {
    std::string error;
    ensure_directory(data_root(), error);
    std::ofstream output(schedule_state_path(), std::ios::trunc);
    for (const auto& entry : state) {
        output << entry.first << '\t' << entry.second << '\n';
    }
}

bool run_and_capture(const std::vector<std::string>& argv, std::string* output, std::string* error) {
    if (argv.empty()) {
        return false;
    }
    const std::string resolved = find_executable(argv.front());
    if (resolved.empty()) {
        if (error) {
            *error = argv.front() + " not found";
        }
        return false;
    }
    int pipe_fds[2];
    if (pipe(pipe_fds) != 0) {
        return false;
    }
    std::vector<char*> exec_argv;
    for (const auto& arg : argv) {
        exec_argv.push_back(const_cast<char*>(arg.c_str()));
    }
    exec_argv.push_back(nullptr);
    const pid_t pid = fork();
    if (pid < 0) {
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        return false;
    }
    if (pid == 0) {
        setsid();
        close(pipe_fds[0]);
        dup2(pipe_fds[1], STDOUT_FILENO);
        dup2(pipe_fds[1], STDERR_FILENO);
        close(pipe_fds[1]);
        execv(resolved.c_str(), exec_argv.data());
        _exit(127);
    }
    close(pipe_fds[1]);
    std::string collected;
    char buffer[256];
    ssize_t bytes = 0;
    while ((bytes = read(pipe_fds[0], buffer, sizeof(buffer))) > 0) {
        if (collected.size() < 16384) {
            collected.append(buffer, static_cast<std::size_t>(bytes));
        }
    }
    close(pipe_fds[0]);
    int status = 0;
    waitpid(pid, &status, 0);
    if (output) {
        *output = collected;
    }
    if (!(WIFEXITED(status) && WEXITSTATUS(status) == 0)) {
        if (error) {
            *error = collected.empty() ? "helper failed" : collected;
        }
        return false;
    }
    return true;
}

void spawn_detached(const std::vector<std::string>& argv, bool as_root, const std::string& log_path) {
    if (argv.empty()) {
        return;
    }
    std::vector<std::string> command = argv;
    if (as_root) {
        command.insert(command.begin(), {"sudo", "-n", "--"});
    }
    const std::string resolved = find_executable(command.front());
    if (resolved.empty()) {
        return;
    }
    std::vector<char*> exec_argv;
    for (auto& arg : command) {
        exec_argv.push_back(arg.data());
    }
    exec_argv.push_back(nullptr);
    const pid_t child = fork();
    if (child != 0) {
        if (child > 0) {
            int status = 0;
            waitpid(child, &status, 0);
        }
        return;
    }
    setsid();
    const pid_t grandchild = fork();
    if (grandchild != 0) {
        _exit(0);
    }
    const int fd = open(log_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd >= 0) {
        dup2(fd, STDOUT_FILENO);
        dup2(fd, STDERR_FILENO);
        close(fd);
    }
    const int null_fd = open("/dev/null", O_RDONLY);
    if (null_fd >= 0) {
        dup2(null_fd, STDIN_FILENO);
        close(null_fd);
    }
    execv(resolved.c_str(), exec_argv.data());
    _exit(127);
}

} // namespace

std::string automation_config_path() {
    return (std::filesystem::path(data_root()) / "automation.json").string();
}

AutomationConfig load_automation_config() {
    AutomationConfig config;
    std::ifstream input(automation_config_path());
    if (!input) {
        return config;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    const std::string text = buffer.str();
    config.enabled = extract_bool(text, "enabled", false);
    config.webhook_url = extract_string(text, "webhook_url");
    return config;
}

bool save_automation_config(const AutomationConfig& config, std::string* error) {
    std::string dir_error;
    if (!ensure_directory(data_root(), dir_error)) {
        if (error) {
            *error = dir_error;
        }
        return false;
    }
    const std::string path = automation_config_path();
    const std::string temp = path + ".tmp." + std::to_string(static_cast<long long>(getpid()));
    std::ofstream output(temp, std::ios::binary | std::ios::trunc);
    if (!output) {
        if (error) {
            *error = "cannot write automation config";
        }
        return false;
    }
    output << "{\n  \"enabled\": " << (config.enabled ? "true" : "false") << ",\n"
           << "  \"webhook_url\": \"" << json_escape(config.webhook_url) << "\"\n}\n";
    output.close();
    ::chmod(temp.c_str(), 0600);
    std::error_code ec;
    std::filesystem::rename(temp, path, ec);
    if (ec) {
        if (error) {
            *error = ec.message();
        }
        return false;
    }
    return true;
}

std::string payload_manifest_path(const std::string& script_path) {
    return script_path + ".meta";
}

model::PayloadManifest load_payload_manifest(const std::string& script_path) {
    std::ifstream input(payload_manifest_path(script_path));
    if (!input) {
        model::PayloadManifest manifest;
        manifest.description = "User script.";
        manifest.valid = true;
        return manifest;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    return model::parse_payload_manifest(buffer.str());
}

bool save_payload_manifest(const std::string& script_path,
                           const model::PayloadManifest& manifest,
                           std::string* error) {
    const std::string path = payload_manifest_path(script_path);
    const std::string temp = path + ".tmp." + std::to_string(static_cast<long long>(getpid()));
    std::ofstream output(temp, std::ios::binary | std::ios::trunc);
    if (!output) {
        if (error) {
            *error = "cannot write manifest";
        }
        return false;
    }
    output << model::format_payload_manifest(manifest);
    output.close();
    ::chmod(temp.c_str(), 0600);
    std::error_code ec;
    std::filesystem::rename(temp, path, ec);
    if (ec) {
        if (error) {
            *error = ec.message();
        }
        return false;
    }
    return true;
}

void run_due_scheduled_payloads() {
    const AutomationConfig config = load_automation_config();
    if (!config.enabled) {
        return;
    }
    const long long now = static_cast<long long>(std::time(nullptr));
    auto state = load_schedule_state();
    bool changed = false;
    for (const auto& script : scan_user_scripts(user_scripts_dir())) {
        const model::PayloadManifest manifest = load_payload_manifest(script);
        if (!manifest.enabled || manifest.schedule_seconds <= 0) {
            continue;
        }
        const std::string name = std::filesystem::path(script).filename().string();
        const long long last = state[name];
        if (!model::payload_is_due(manifest.schedule_seconds, last, now)) {
            continue;
        }
        std::vector<std::string> argv;
        if (!model::build_payload_argv(script, manifest, {}, &argv, nullptr)) {
            continue;
        }
        const std::string dir = ensure_loot_dir("payloads");
        if (dir.empty()) {
            continue;
        }
        const std::string log_path =
            (std::filesystem::path(dir) / (name + "_" + utc_stamp() + ".log")).string();
        spawn_detached(argv, manifest.needs_root, log_path);
        state[name] = now;
        changed = true;
    }
    if (changed) {
        save_schedule_state(state);
    }
}

bool send_webhook(const std::string& message, std::string* error) {
    const AutomationConfig config = load_automation_config();
    if (config.webhook_url.empty()) {
        if (error) {
            *error = "no webhook URL configured";
        }
        return false;
    }
    const std::string payload = "{\"text\":\"" + json_escape(message) + "\"}";
    std::string output;
    return run_and_capture(
        {"curl", "-sS", "-m", "8", "-H", "Content-Type: application/json", "-d", payload, config.webhook_url},
        &output,
        error);
}

} // namespace platform
