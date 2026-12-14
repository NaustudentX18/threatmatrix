/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"
#include "shell_context.h"

namespace screen {

// Version, upstream MIT notices, armed-module list and the regulatory
// statement, as one keyboard-scrollable block. The text is never truncated:
// the copyright lines have to stay legible on the 320x170 panel.
class AboutScreen : public BaseScreen {
public:
    explicit AboutScreen(ShellContext& context);

protected:
    void build_content(lv_obj_t* content) override;
    void on_resume() override;

private:
    void focus_text();
    static void key_cb(lv_event_t* event);

    ShellContext& context_;
    lv_obj_t* scroller_{nullptr};
};

} // namespace screen
