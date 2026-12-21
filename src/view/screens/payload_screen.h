/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "focus_list.h"
#include "module_screen.h"
#include "process_runner.h"
#include "../model/payload_manifest.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace view::widgets {
class Toast;
}

namespace screen {

// User payload manager: discovers scripts in the scripts dir with sidecar
// manifests, provides argument forms, runs them through ProcessRunner, and
// includes a multiline autosaving editor for scripts and manifests.
class PayloadScreen : public ModuleScreen {
public:
    explicit PayloadScreen(ModuleContext& context);
    ~PayloadScreen() override;

    bool handle_back() override;

protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

private:
    enum class View { List, Form, Output, Editor, Prompt };
    enum class PromptKind { None, ArgValue, NewName };

    void load_scripts();
    void show_list();
    void open_form();
    void open_editor(const std::string& path, bool script);
    void close_editor();
    void open_prompt(PromptKind kind, const std::string& label, const std::string& value);
    void submit_prompt();
    void close_prompt();
    void activate(int32_t index);
    void run_payload();
    void save_editor_text();
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    static void prompt_ready_cb(lv_event_t* event);
    static void editor_changed_cb(lv_event_t* event);

    View view_{View::List};
    std::vector<std::string> scripts_;
    size_t selected_script_{0};
    model::PayloadManifest manifest_;
    std::map<std::string, std::string> values_;
    bool editor_is_script_{false};
    std::string editor_path_;
    PromptKind prompt_kind_{PromptKind::None};
    int32_t prompt_arg_{-1};
    std::string output_;
    platform::ProcessRunner runner_;
    std::unique_ptr<view::widgets::FocusList> list_;
    std::unique_ptr<view::widgets::Toast> toast_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* text_box_{nullptr};
    lv_obj_t* text_label_{nullptr};
    lv_obj_t* editor_ta_{nullptr};
    lv_obj_t* prompt_box_{nullptr};
    lv_obj_t* prompt_label_{nullptr};
    lv_obj_t* prompt_input_{nullptr};
};

std::unique_ptr<ModuleScreen> create_payload_screen(ModuleContext& context);

} // namespace screen
