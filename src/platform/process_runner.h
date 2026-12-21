/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <sys/types.h>

#include "lvgl.h"

namespace platform {

// Runs one external command as a child process and streams its stdout and
// stderr back to the caller. The app ships no protocol implementations of
// its own: embedded Linux already has the real binaries (iw, bluetoothctl,
// user scripts, ...), so this just launches and supervises them.
//
// Threading: a background reader thread only touches the mutex-protected
// buffer and never calls LVGL (which is not thread-safe). An lv_timer on the
// LVGL thread polls that buffer and invokes the owner callback, so callers
// touch LVGL objects directly without their own locking.
//
// The design follows the proven pattern in Bruce CardputerZero's
// process_runner (AGPL-3.0); this implementation is Threat Matrix's own.
class ProcessRunner {
public:
    // Called on the LVGL thread with newly captured text (may be empty) and
    // whether the process has exited.
    using UpdateCallback = void (*)(void* owner, const std::string& text, bool exited);

    ProcessRunner();
    ~ProcessRunner();

    ProcessRunner(const ProcessRunner&) = delete;
    ProcessRunner& operator=(const ProcessRunner&) = delete;

    // Starts argv[0] with the remaining entries as arguments. Must be called
    // from the LVGL thread. Returns false if a process is already running or
    // fork/pipe setup failed. The child always gets a pipe on stdin (an empty,
    // immediately-closed pipe when `stdin_payload` is empty) - never the app's
    // own stdin, which APPLaunch backs with /dev/null. Some tools (BlueZ's
    // btmgmt) epoll their stdin at startup and exit silently when that is not
    // a pollable pipe. A non-empty `stdin_payload` is written to the child's
    // stdin and the pipe closed right away - that is how a sudo password
    // reaches `sudo -S` (via pipe, never argv, never logged).
    // When `as_root` is true the argv runs through `sudo -n --` (argv-only,
    // no shell), so raw sockets, monitor mode, hostapd and iptables work on
    // devices whose user has passwordless sudo. If sudo needs a password the
    // child fails immediately and the output says so.
    bool start(const std::vector<std::string>& argv, UpdateCallback on_update, void* owner,
               const std::string& stdin_payload = {}, bool as_root = false);

    // Sends SIGTERM to the child's process group and waits for the reader
    // thread to finish. Safe to call when nothing is running. Must be called
    // from the LVGL thread.
    void stop();

    bool running() const;

    // Output the process wrote that the poll timer did not deliver before
    // stop() removed the timer. Call on the LVGL thread after stop().
    std::string take_pending_output();

private:
    static void poll_timer_cb(lv_timer_t* timer);
    void reader_thread_main();
    void join_reader();

    std::mutex mutex_;
    std::string pending_text_;
    bool pending_exit_{false};

    std::thread reader_thread_;
    UpdateCallback on_update_{nullptr};
    void* owner_{nullptr};
    lv_timer_t* poll_timer_{nullptr};
    std::atomic<pid_t> child_pid_{-1};
    int read_fd_{-1};
    std::atomic<bool> running_{false};
};

} // namespace platform
