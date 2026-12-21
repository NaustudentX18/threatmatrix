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
#include <string>
#include <vector>

namespace screen {

// Module list for one category, with type-to-filter. The filter is a focused
// one-line text area: typing narrows the list live, Enter hands focus to the
// (filtered) list so F/X/Z/C + ENTER still drive it, and ESC clears the filter
// before it pops the screen. Rebuilding the list on every keystroke is leak-free
// because FocusList::clear() removes the old rows from the focus group.
class CategoryScreen : public BaseScreen {
public:
    CategoryScreen(ShellContext& context, std::size_t category_index);

protected:
    void build_content(lv_obj_t* content) override;
    void on_resume() override;
    bool handle_back() override;

private:
    void rebuild_list();
    static void filter_changed_cb(lv_event_t* event);
    static void filter_ready_cb(lv_event_t* event);

    ShellContext& context_;
    std::size_t category_index_;
    std::unique_ptr<view::widgets::FocusList> list_;
    std::vector<std::size_t> row_module_index_;
    lv_obj_t* filter_ta_{nullptr};
    std::string filter_;
};

} // namespace screen