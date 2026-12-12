/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"
#include "focus_list.h"
#include "shell_context.h"

#include <functional>
#include <memory>

namespace screen {

// First-run authorized-use notice. Shown until it is acknowledged with an
// explicit key press; Esc refuses and exits the app.
class FirstRunScreen : public BaseScreen {
public:
    FirstRunScreen(ShellContext& context, std::function<void()> on_acknowledge);

protected:
    void build_content(lv_obj_t* content) override;
    void on_resume() override;
    bool handle_back() override;

private:
    ShellContext& context_;
    std::function<void()> on_acknowledge_;
    std::unique_ptr<view::widgets::FocusList> list_;
};

} // namespace screen
