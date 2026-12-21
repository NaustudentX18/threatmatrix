/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"
#include "focus_list.h"
#include "shell_context.h"

#include <cstddef>
#include <memory>
#include <vector>

namespace screen {

// Root menu: module categories followed by the shell entries (Settings,
// About, ...). Only implemented destinations are listed.
class RootScreen : public BaseScreen {
public:
    explicit RootScreen(ShellContext& context);

protected:
    void build_content(lv_obj_t* content) override;
    void on_resume() override;

 private:
    struct Action {
        bool shell{false};
        std::size_t index{0};
    };

    ShellContext& context_;
    std::unique_ptr<view::widgets::FocusList> list_;
    std::vector<Action> actions_;
};

} // namespace screen
