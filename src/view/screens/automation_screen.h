/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "focus_list.h"
#include "module_screen.h"
#include "scheduler.h"

#include <memory>
#include <string>

namespace view::widgets {
class Toast;
}

namespace screen {

// Automation settings: global scheduler toggle, webhook URL, run-due-now and
// webhook test actions. Scheduled payloads are described by their sidecar
// manifests (`schedule_seconds`, `enabled`).
class AutomationScreen : public ModuleScreen {
public:
    explicit AutomationScreen(ModuleContext& context);
    ~AutomationScreen() override;

    bool handle_back() override;

protected:
    void start_module() override;
    void build_module(lv_obj_t* module_area) override;

private:
    void refresh();
    void activate(int32_t index);
    void adjust(int32_t index, int direction);
    void submit_url();
    void close_prompt();
    static void prompt_ready_cb(lv_event_t* event);

    platform::AutomationConfig config_;
    std::unique_ptr<view::widgets::FocusList> list_;
    std::unique_ptr<view::widgets::Toast> toast_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* prompt_box_{nullptr};
    lv_obj_t* prompt_label_{nullptr};
    lv_obj_t* prompt_input_{nullptr};
};

std::unique_ptr<ModuleScreen> create_automation_screen(ModuleContext& context);

} // namespace screen
