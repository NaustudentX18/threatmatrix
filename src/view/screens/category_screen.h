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

namespace screen {

// Module list for one category. Each row carries the honest gate state of
// the module: ready, unavailable, or active (needs confirmation).
class CategoryScreen : public BaseScreen {
public:
    CategoryScreen(ShellContext& context, std::size_t category_index);

protected:
    void build_content(lv_obj_t* content) override;
    void on_resume() override;

private:
    ShellContext& context_;
    std::size_t category_index_;
    std::unique_ptr<view::widgets::FocusList> list_;
};

} // namespace screen
