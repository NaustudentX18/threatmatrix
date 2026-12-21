/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_screen.h"
#include "process_runner.h"

#include <string>

namespace screen {

// Authenticated WebUI/remote console. Off by default: opening this module
// starts the packaged webui.py helper on port 8080 with a per-session token
// read from stdin (never argv). Shows the URL + token and stops the server on
// exit. Requires python3 and root only for framebuffer/uinput access.
class WebUiScreen : public ModuleScreen {
public:
    explicit WebUiScreen(ModuleContext& context);
    ~WebUiScreen() override;

protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

private:
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);

    platform::ProcessRunner runner_;
    bool stopped_{false};
    std::string token_;
    std::string url_;
    std::string output_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* url_label_{nullptr};
    lv_obj_t* token_label_{nullptr};
    lv_obj_t* log_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_webui_screen(ModuleContext& context);

} // namespace screen
