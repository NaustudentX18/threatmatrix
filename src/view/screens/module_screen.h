/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"
#include "shell_context.h"

#include <string>

namespace screen {

// Base class for every module. It owns the four honest states and the two
// gates: the detected capability and, for anything that transmits, the
// per-session authorized-use confirmation.
//
// Threading: set_state() and every LVGL call must happen on the UI thread.
// Background work reports back through lv_async_call().
class ModuleScreen : public BaseScreen {
public:
    enum class State {
        Unavailable,
        Confirming,
        Starting,
        Running,
        Failed,
    };

    explicit ModuleScreen(ModuleContext& context);

    void set_state(State state, const std::string& detail = {});
    State state() const;

    void on_open() override;
    void on_close() override;
    view::widgets::HelpContent help_content() const override;

protected:
    // Real setup. Must end in Running or Failed; a module that returns
    // without reporting a state is failed with an explicit reason.
    virtual void start_module() = 0;
    // Builds the running UI inside the module area.
    virtual void build_module(lv_obj_t* module_area) = 0;
    // Releases radios, files and threads. Called once from on_close().
    virtual void stop_module() {
    }

    // Module screens build their UI in render_state(), driven by set_state()
    // from on_open(). BaseScreen::init() -- called from this class's ctor --
    // requires this pure virtual to be overridden, so supply an empty one.
    void build_content(lv_obj_t* content) override;

    ModuleContext& context();

private:
    void begin();
    void render_state();
    void confirm_and_start();
    void show_confirmation();
    void hide_confirmation();
    static void confirm_clicked_cb(lv_event_t* event);

    ModuleContext& context_;
    State state_{State::Starting};
    std::string detail_;
    bool started_{false};
    bool stopped_{false};
    bool module_built_{false};
    lv_obj_t* status_box_{nullptr};
    lv_obj_t* status_title_{nullptr};
    lv_obj_t* status_detail_{nullptr};
    lv_obj_t* module_area_{nullptr};
    lv_obj_t* confirm_row_{nullptr};
    bool confirm_registered_{false};
};

} // namespace screen
