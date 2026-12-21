/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"
#include "process_runner.h"
#include "shell_context.h"

namespace screen {

// An in-app shell: commands typed here run in-session through
// platform::ProcessRunner (`sh -c "<command>"`, so pipes and quoting work),
// their stdout/stderr stream live into a capped, tail-following log, and a
// leading `sudo ` runs the command as root (the device user has passwordless
// sudo). ESC first clears the command line, then pops; popping stops the
// child, so no process is ever orphaned.
class TerminalScreen : public BaseScreen {
public:
    explicit TerminalScreen(ShellContext& context);
    // Defined in the .cpp: stops the runner explicitly, mirroring
    // ToolModuleScreen, instead of relying on member destruction order.
    ~TerminalScreen() override;

protected:
    void build_content(lv_obj_t* content) override;
    void on_resume() override;
    void on_close() override;
    bool handle_back() override;
    view::widgets::HelpContent help_content() const override;

private:
    void run_command();
    void append_log(const std::string& text);
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    static void input_ready_cb(lv_event_t* event);

    ShellContext& context_;
    platform::ProcessRunner runner_;
    lv_obj_t* log_box_{nullptr};
    lv_obj_t* log_label_{nullptr};
    lv_obj_t* input_ta_{nullptr};
};

// Factory for the shell entry list (Settings, About, Terminal, ...).
std::unique_ptr<screen::BaseScreen> create_terminal_screen(screen::ShellContext& context);

} // namespace screen