/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "report.h"

#include "engagement.h"
#include "executable.h"
#include "loot.h"
#include "../model/report_format.h"
#include "../model/sha256.h"

#include <chrono>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <sstream>
#include <vector>

#include <sys/wait.h>
#include <unistd.h>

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

std::string local_stamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t timestamp = std::chrono::system_clock::to_time_t(now);
    std::tm local{};
    localtime_r(&timestamp, &local);
    char buffer[32]{};
    std::strftime(buffer, sizeof(buffer), "%Y%m%d_%H%M%S", &local);
    return buffer;
}

bool run_program(const std::vector<std::string>& argv, std::string* output, std::string* error) {
    if (argv.empty()) {
        return false;
    }
    int pipe_fds[2];
    if (pipe(pipe_fds) != 0) {
        if (error) {
            *error = "pipe failed";
        }
        return false;
    }
    std::string resolved = find_executable(argv.front());
    if (resolved.empty()) {
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        if (error) {
            *error = argv.front() + " not found";
        }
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
        if (error) {
            *error = "fork failed";
        }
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
    char buffer[512];
    ssize_t bytes = 0;
    while ((bytes = read(pipe_fds[0], buffer, sizeof(buffer))) > 0) {
        collected.append(buffer, static_cast<std::size_t>(bytes));
        if (collected.size() > 64 * 1024) {
            break;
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

} // namespace

std::string generate_report(ReportFormat format, std::string* error) {
    const model::ReportEngagement engagement = load_engagement();
    std::vector<model::ReportFile> files;
    std::error_code fs_error;
    const std::filesystem::path root(loot_root());
    if (std::filesystem::is_directory(root, fs_error)) {
        for (const auto& item : list_loot_files()) {
            const std::filesystem::path path(item.path);
            const std::string name = path.filename().string();
            if (name.rfind("report_", 0) == 0 || name.rfind("loot_", 0) == 0 && path.extension() == ".zip") {
                continue;
            }
            model::ReportFile entry;
            entry.path = item.relative;
            entry.bytes = item.bytes;
            entry.sha256 = model::sha256_file_hex(item.path);
            files.push_back(std::move(entry));
        }
    }
    const std::string generated = utc_now();
    std::string content;
    const char* extension = ".md";
    switch (format) {
    case ReportFormat::Markdown:
        content = model::format_report_markdown(engagement, files, generated);
        extension = ".md";
        break;
    case ReportFormat::Html:
        content = model::format_report_html(engagement, files, generated);
        extension = ".html";
        break;
    case ReportFormat::Json:
        content = model::format_report_json(engagement, files, generated);
        extension = ".json";
        break;
    }
    const std::string path =
        (std::filesystem::path(loot_root()) /
         ("report_" + local_stamp() + "_" + std::to_string(static_cast<int>(getpid())) + extension))
            .string();
    if (!write_loot_text(path, content, error)) {
        return {};
    }
    append_timeline("report_generated", std::filesystem::path(path).filename().string());
    return path;
}

bool package_loot_zip(const std::string& helper_script, std::string* out_path, std::string* error) {
    if (helper_script.empty()) {
        if (error) {
            *error = "zip helper missing";
        }
        return false;
    }
    const std::string root = loot_root();
    const std::string zip_path =
        (std::filesystem::path(root) /
         ("loot_" + local_stamp() + "_" + std::to_string(static_cast<int>(getpid())) + ".zip"))
            .string();
    std::string output;
    if (!run_program({"python3", helper_script, "--loot", root, "--out", zip_path}, &output, error)) {
        return false;
    }
    append_timeline("loot_packaged", std::filesystem::path(zip_path).filename().string());
    if (out_path) {
        *out_path = zip_path;
    }
    return true;
}

} // namespace platform
