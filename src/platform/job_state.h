/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <sys/types.h>

#include <string>
#include <vector>

namespace platform {

// A supervised child process recorded on disk so a later launch can clean up
// after a crash or SIGKILL. The start time from /proc/<pid>/stat binds the
// record to the exact process instance: a recycled PID with a different start
// time is never touched.
struct JobRecord {
    pid_t pid{0};
    unsigned long long starttime{0};
    std::string label;
};

// Field 22 (starttime) of a /proc/<pid>/stat line. Handles a comm value with
// spaces/parentheses by parsing after the last ')'. Returns 0 when malformed.
unsigned long long parse_proc_stat_starttime(const std::string& stat_line);

// Reads the current start time for `pid`; false when the process is gone.
bool read_process_starttime(pid_t pid, unsigned long long* starttime);

// Records a child process under <data root>/jobs/<pid>.job (0600) and removes
// it again with forget_job(). Safe to call when the child already exited.
bool record_job(pid_t pid, const std::string& label);
void forget_job(pid_t pid);

// Reads all recorded jobs (records whose process no longer exists are still
// returned; cleanup_stale_jobs() removes them).
std::vector<JobRecord> list_recorded_jobs();

// Cleans up jobs left behind by a previous run. For each record whose PID is
// alive AND whose /proc start time matches, SIGTERMs the child's process
// group and escalates to SIGKILL after 300 ms. A record whose PID was reused
// is discarded without signalling. Returns the killed PIDs.
std::vector<pid_t> cleanup_stale_jobs();

} // namespace platform
