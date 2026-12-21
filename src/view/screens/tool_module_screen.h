/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_screen.h"
#include "process_runner.h"

namespace screen {

// Runs one catalogued device binary (argv from the registry) and streams its
// stdout/stderr live into a scrollable log. A tool whose binary is absent gets
// the honest "not installed" state instead of a crash or fake output.
class ToolModuleScreen : public ModuleScreen {
public:
    explicit ToolModuleScreen(ModuleContext& context);
    ~ToolModuleScreen() override;

protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

private:
    void append_log(const std::string& text);
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);

    platform::ProcessRunner runner_;
    lv_obj_t* log_box_{nullptr};
    lv_obj_t* log_label_{nullptr};
};

// Factory for command-backed modules. One data entry (argv) in the registry
// is all it takes to add a tool; no per-tool screen code.
std::unique_ptr<ModuleScreen> create_tool_module_screen(ModuleContext& context);

} // namespace screen