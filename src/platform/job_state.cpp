/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "job_state.h"

#include "paths.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <thread>

#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

namespace platform {
namespace {

constexpr auto kKillGrace = std::chrono::milliseconds(300);

std::string jobs_directory() {
    return (std::filesystem::path(data_root()) / "jobs").string();
}

std::string job_path(pid_t pid) {
    return (std::filesystem::path(jobs_directory()) / (std::to_string(static_cast<long long>(pid)) + ".job"))
        .string();
}

bool parse_job_file(const std::filesystem::path& path, JobRecord& record) {
    std::ifstream input(path);
    if (!input) {
        return false;
    }
    std::string line;
    while (std::getline(input, line)) {
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const std::string key = line.substr(0, equals);
        const std::string value = line.substr(equals + 1);
        if (key == "pid") {
            record.pid = static_cast<pid_t>(std::atoi(value.c_str()));
        }
        else if (key == "starttime") {
            record.starttime = std::strtoull(value.c_str(), nullptr, 10);
        }
        else if (key == "label") {
            record.label = value;
        }
    }
    return record.pid > 0 && record.starttime != 0;
}

bool process_alive(pid_t pid) {
    return pid > 0 && ::kill(pid, 0) == 0;
}

} // namespace

unsigned long long parse_proc_stat_starttime(const std::string& stat_line) {
    const std::size_t close = stat_line.rfind(')');
    if (close == std::string::npos) {
        return 0;
    }
    std::istringstream stream(stat_line.substr(close + 1));
    // Field 3 (state) is the first token after ")". Field 22 is 19 tokens
    // further on (index 19 when state is index 0).
    std::string token;
    for (int index = 0; index <= 19; ++index) {
        if (!(stream >> token)) {
            return 0;
        }
    }
    return std::strtoull(token.c_str(), nullptr, 10);
}

bool read_process_starttime(pid_t pid, unsigned long long* starttime) {
    if (starttime == nullptr || pid <= 0) {
        return false;
    }
    std::ifstream stat_file("/proc/" + std::to_string(static_cast<long long>(pid)) + "/stat");
    if (!stat_file) {
        return false;
    }
    std::string line;
    std::getline(stat_file, line);
    const unsigned long long value = parse_proc_stat_starttime(line);
    if (value == 0) {
        return false;
    }
    *starttime = value;
    return true;
}

bool record_job(pid_t pid, const std::string& label) {
    if (pid <= 0) {
        return false;
    }
    unsigned long long starttime = 0;
    if (!read_process_starttime(pid, &starttime)) {
        return false;
    }
    std::string error;
    if (!ensure_directory(jobs_directory(), error)) {
        return false;
    }
    const std::string path = job_path(pid);
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    if (!output) {
        return false;
    }
    output << "pid=" << static_cast<long long>(pid) << "\n";
    output << "starttime=" << starttime << "\n";
    output << "label=" << label << "\n";
    output.close();
    ::chmod(path.c_str(), 0600);
    return static_cast<bool>(output);
}

void forget_job(pid_t pid) {
    if (pid <= 0) {
        return;
    }
    std::error_code error;
    std::filesystem::remove(job_path(pid), error);
}

std::vector<JobRecord> list_recorded_jobs() {
    std::vector<JobRecord> records;
    std::error_code error;
    const std::filesystem::path dir(jobs_directory());
    if (!std::filesystem::is_directory(dir, error)) {
        return records;
    }
    for (const auto& entry : std::filesystem::directory_iterator(dir, error)) {
        if (error) {
            break;
        }
        if (entry.path().extension() != ".job") {
            continue;
        }
        JobRecord record;
        if (parse_job_file(entry.path(), record)) {
            records.push_back(std::move(record));
        }
    }
    return records;
}

std::vector<pid_t> cleanup_stale_jobs() {
    std::vector<pid_t> killed;
    std::error_code error;
    const std::filesystem::path dir(jobs_directory());
    if (!std::filesystem::is_directory(dir, error)) {
        return killed;
    }
    const pid_t self = ::getpid();
    const pid_t self_group = ::getpgrp();
    for (const auto& entry : std::filesystem::directory_iterator(dir, error)) {
        if (error) {
            break;
        }
        if (entry.path().extension() != ".job") {
            continue;
        }
        JobRecord record;
        if (!parse_job_file(entry.path(), record)) {
            std::filesystem::remove(entry.path(), error);
            continue;
        }
        if (record.pid == self || record.pid == self_group) {
            continue;
        }
        unsigned long long current_start = 0;
        if (!read_process_starttime(record.pid, &current_start) || current_start != record.starttime) {
            // Process gone, or its PID was recycled by an unrelated program.
            std::filesystem::remove(entry.path(), error);
            continue;
        }
        // The supervised child is a session leader (setsid), so its process
        // group id equals its pid; signal the whole group.
        ::kill(-record.pid, SIGTERM);
        const auto deadline = std::chrono::steady_clock::now() + kKillGrace;
        while (process_alive(record.pid) && std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        if (process_alive(record.pid)) {
            ::kill(-record.pid, SIGKILL);
            ::kill(record.pid, SIGKILL);
        }
        // Reap if this process happens to be the parent of a zombie.
        int status = 0;
        ::waitpid(record.pid, &status, WNOHANG);
        std::filesystem::remove(entry.path(), error);
        killed.push_back(record.pid);
    }
    return killed;
}

} // namespace platform
