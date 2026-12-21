/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "process_runner.h"

#include "executable.h"
#include "job_state.h"

#include <array>
#include <cerrno>
#include <chrono>
#include <cstring>
#include <thread>

#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

namespace platform {
namespace {

constexpr std::size_t kReadChunkSize = 512;
constexpr std::size_t kMaxPendingText = 256 * 1024;
constexpr uint32_t kPollPeriodMs = 50;
constexpr uint32_t kStopGraceMs = 300;

} // namespace

ProcessRunner::ProcessRunner() = default;

ProcessRunner::~ProcessRunner() {
    stop();
}

bool ProcessRunner::start(const std::vector<std::string>& argv,
                          UpdateCallback on_update,
                          void* owner,
                          const std::string& stdin_payload,
                          bool as_root) {
    if (running_ || argv.empty() || !on_update) {
        return false;
    }

    // A previous run may have finished on its own (running_ == false) but
    // left its thread joinable; joining now avoids terminate() on reassign.
    join_reader();

    {
        std::lock_guard<std::mutex> lock(mutex_);
        pending_text_.clear();
        pending_exit_ = false;
    }

    int pipe_fds[2];
    if (pipe(pipe_fds) != 0) {
        return false;
    }

    // The child always gets a stdin pipe, closed right away when there is no
    // payload: it sees an immediate EOF like /dev/null, but a pipe is
    // pollable while /dev/null is not (see the header note on btmgmt).
    int stdin_fds[2];
    if (pipe(stdin_fds) != 0) {
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        return false;
    }

    // Resolve the binary before fork: the child must not allocate. `find_executable`
    // also covers /usr/sbin, which a systemd user service's PATH omits.
    // Root runs go through `sudo -n -- <argv>`; the argument vector is passed
    // through unchanged (no shell string is ever built).
    std::vector<std::string> command = argv;
    if (as_root) {
        command.insert(command.begin(), {"sudo", "-n", "--"});
    }
    const std::string resolved = find_executable(command.front());
    std::vector<char*> exec_argv;
    exec_argv.reserve(command.size() + 1);
    for (const auto& arg : command) {
        exec_argv.push_back(const_cast<char*>(arg.c_str()));
    }
    exec_argv.push_back(nullptr);

    const pid_t pid = fork();
    if (pid < 0) {
        close(pipe_fds[0]);
        close(pipe_fds[1]);
        close(stdin_fds[0]);
        close(stdin_fds[1]);
        return false;
    }

    if (pid == 0) {
        // Child: own process group so stop() can signal the whole tree;
        // stdout and stderr both routed into the pipe so the log shows
        // everything in order.
        setsid();
        close(pipe_fds[0]);
        dup2(pipe_fds[1], STDOUT_FILENO);
        dup2(pipe_fds[1], STDERR_FILENO);
        close(pipe_fds[1]);
        dup2(stdin_fds[0], STDIN_FILENO);
        close(stdin_fds[0]);
        close(stdin_fds[1]);

        if (!resolved.empty()) {
            execv(resolved.c_str(), exec_argv.data());
        }
        else {
            execvp(exec_argv[0], exec_argv.data());
        }
        // execvp failed in the child: report through the very pipe the app
        // reads, so a missing tool still lands in the log view.
        std::string message = "exec failed: " + argv[0] + ": " + std::strerror(errno) + "\n";
        if (errno == ENOENT) {
            message += "hint: '" + argv[0] + "' is not installed on this device.\n";
            message += "      Install it, e.g.: sudo apt install " + argv[0] + "\n";
        }
        else if (errno == EACCES || errno == EPERM) {
            message += "hint: permission denied - check the file mode, or run with sudo.\n";
        }
        (void)write(STDERR_FILENO, message.c_str(), message.size());
        _exit(127);
    }

    close(pipe_fds[1]);
    // Parent never reads the child's stdin: close the read end and feed the
    // optional payload through the write end, then close it.
    close(stdin_fds[0]);
    if (!stdin_payload.empty()) {
        std::size_t offset = 0;
        const std::string payload = stdin_payload + "\n";
        while (offset < payload.size()) {
            const ssize_t written = ::write(stdin_fds[1], payload.data() + offset, payload.size() - offset);
            if (written <= 0) {
                if (written < 0 && errno == EINTR) {
                    continue;
                }
                break; // child died before reading; nothing sensible to do
            }
            offset += static_cast<std::size_t>(written);
        }
    }
    close(stdin_fds[1]);
    child_pid_ = pid;
    read_fd_ = pipe_fds[0];
    on_update_ = on_update;
    owner_ = owner;
    running_ = true;
    record_job(pid, argv.front());

    reader_thread_ = std::thread(&ProcessRunner::reader_thread_main, this);
    poll_timer_ = lv_timer_create(poll_timer_cb, kPollPeriodMs, this);
    return true;
}

void ProcessRunner::stop() {
    // SIGTERM the child's process group first, then escalate to SIGKILL after
    // a short grace period so a tool that ignores SIGTERM cannot freeze the
    // UI thread inside join_reader().
    if (running_) {
        const pid_t pid = child_pid_.load();
        if (pid > 0) {
            kill(-pid, SIGTERM);
        }
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(kStopGraceMs);
        while (running_ && std::chrono::steady_clock::now() < deadline) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
        if (running_) {
            const pid_t stubborn = child_pid_.load();
            if (stubborn > 0) {
                kill(-stubborn, SIGKILL);
            }
        }
    }

    join_reader();

    if (poll_timer_) {
        lv_timer_delete(poll_timer_);
        poll_timer_ = nullptr;
    }
}

void ProcessRunner::join_reader() {
    if (reader_thread_.joinable()) {
        reader_thread_.join();
    }
}

bool ProcessRunner::running() const {
    return running_;
}

std::string ProcessRunner::take_pending_output() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::string text;
    text.swap(pending_text_);
    pending_exit_ = false;
    return text;
}

void ProcessRunner::reader_thread_main() {
    std::array<char, kReadChunkSize> buffer{};

    ssize_t bytes_read;
    while ((bytes_read = read(read_fd_, buffer.data(), buffer.size())) > 0) {
        std::lock_guard<std::mutex> lock(mutex_);
        // A chatty tool must not grow the pending buffer without bound while
        // the LVGL poll timer is busy. Keep the newest tail; the UI screens
        // only display the tail of a log anyway.
        pending_text_.append(buffer.data(), static_cast<std::size_t>(bytes_read));
        if (pending_text_.size() > kMaxPendingText) {
            pending_text_.erase(0, pending_text_.size() - kMaxPendingText);
        }
    }

    close(read_fd_);
    read_fd_ = -1;

    int status = 0;
    const pid_t waited_pid = child_pid_.load();
    waitpid(waited_pid, &status, 0);
    forget_job(waited_pid);
    child_pid_ = -1;
    running_ = false;

    std::lock_guard<std::mutex> lock(mutex_);
    pending_exit_ = true;
}

void ProcessRunner::poll_timer_cb(lv_timer_t* timer) {
    auto* self = static_cast<ProcessRunner*>(lv_timer_get_user_data(timer));

    std::string text;
    bool exited;
    {
        std::lock_guard<std::mutex> lock(self->mutex_);
        text.swap(self->pending_text_);
        exited = self->pending_exit_;
        self->pending_exit_ = false;
    }

    if (self->on_update_ && (!text.empty() || exited)) {
        self->on_update_(self->owner_, text, exited);
    }

    // Once the exit has been delivered the timer has nothing left to do; the
    // reader thread is joined lazily on the next start()/stop().
    if (exited) {
        lv_timer_delete(timer);
        if (self->poll_timer_ == timer) {
            self->poll_timer_ = nullptr;
        }
    }
}

} // namespace platform
