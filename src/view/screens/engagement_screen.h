/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_screen.h"
#include "focus_list.h"
#include "../model/report_format.h"

#include <memory>
#include <string>

namespace view::widgets {
class Toast;
}

namespace screen {

// Engagement metadata + report/archive actions: name/operator/scope/
// authorization note persisted under the loot root, MD/HTML/JSON report
// generation and ZIP packaging with SHA256SUMS.
class EngagementScreen : public ModuleScreen {
public:
    explicit EngagementScreen(ModuleContext& context);
    ~EngagementScreen() override;

    bool handle_back() override;

protected:
    void start_module() override;
    void build_module(lv_obj_t* module_area) override;

private:
    void refresh();
    void activate(int32_t index);
    void prompt_field(int32_t index);
    void submit_prompt();
    void close_prompt();
    static void prompt_ready_cb(lv_event_t* event);

    model::ReportEngagement engagement_;
    std::unique_ptr<view::widgets::FocusList> list_;
    std::unique_ptr<view::widgets::Toast> toast_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* prompt_box_{nullptr};
    lv_obj_t* prompt_label_{nullptr};
    lv_obj_t* prompt_input_{nullptr};
    int32_t prompt_field_{-1};
};

std::unique_ptr<ModuleScreen> create_engagement_screen(ModuleContext& context);

} // namespace screen
