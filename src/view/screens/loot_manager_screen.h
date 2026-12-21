/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_screen.h"
#include "focus_list.h"
#include "loot.h"

#include <memory>
#include <string>
#include <vector>

namespace view::widgets {
class Toast;
}

namespace screen {

// Loot browser with preview, rename and delete. All mutations stay inside
// the loot root and are recorded in timeline.jsonl.
class LootManagerScreen : public ModuleScreen {
public:
    explicit LootManagerScreen(ModuleContext& context);
    ~LootManagerScreen() override;

    bool handle_back() override;

protected:
    void start_module() override;
    void build_module(lv_obj_t* module_area) override;

private:
    enum class View { List, Actions, ConfirmDelete, Preview, Rename };
    void show_list();
    void show_actions();
    void activate(int32_t index);
    void preview_file(const std::string& path);
    void open_rename();
    void submit_rename();
    void close_prompt();
    static void prompt_ready_cb(lv_event_t* event);

    View view_{View::List};
    std::vector<platform::LootFile> files_;
    size_t selected_{0};
    std::unique_ptr<view::widgets::FocusList> list_;
    std::unique_ptr<view::widgets::Toast> toast_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* text_box_{nullptr};
    lv_obj_t* text_label_{nullptr};
    lv_obj_t* prompt_box_{nullptr};
    lv_obj_t* prompt_label_{nullptr};
    lv_obj_t* prompt_input_{nullptr};
};

std::unique_ptr<ModuleScreen> create_loot_manager_screen(ModuleContext& context);

} // namespace screen
