/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_viewmodel.h"
#include "help_popup.h"
#include "lvgl.h"
#include "navbar.h"
#include "titlebar.h"

#include <memory>
#include <string>
#include <vector>

namespace app {
class AssetManager;
}

namespace screen {

// One 320x170 screen: title bar, content area, hint bar. Screens are
// keyboard-first: focusables are registered in the default LVGL group and
// the hint bar says what the keys do here.
class BaseScreen {
public:
    BaseScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets);
    virtual ~BaseScreen();

    BaseScreen(const BaseScreen&) = delete;
    BaseScreen& operator=(const BaseScreen&) = delete;

    void init();
    lv_obj_t* root() const;
    lv_obj_t* content() const;

    // Focus group owned by this screen. Every focusable of the screen lives in
    // it, so a key can never move focus onto a screen that is not displayed.
    // The shell points the keypad at the visible screen's group.
    lv_group_t* group() const;

    void set_title(const std::string& title);
    void set_nav_hints(std::vector<view::widgets::NavHint> hints);

    // Short Esc. Return true when the screen consumed it, for example by
    // closing a modal; false lets the shell pop the screen.
    virtual bool handle_back();

    // Called by the shell's global key listener (F12 / kKeyExport). Screens
    // that own exportable data override this; the default does nothing.
    virtual void export_loot_now() {
    }

    // Key reference for the help popup on this screen.
    virtual view::widgets::HelpContent help_content() const;

    // Called by the shell once the screen is constructed and loaded. Start
    // work here, never in a constructor: virtual dispatch is not available
    // while a derived class is still being constructed.
    virtual void on_open() {
    }

    // Called by the shell when the screen becomes visible again after a
    // deeper screen was popped. Re-take keyboard focus here.
    virtual void on_resume() {
    }

    // Called by the shell before the screen is destroyed. Release radios,
    // files and threads here; a destructor cannot reach derived overrides.
    virtual void on_close() {
    }

protected:
    virtual void build_content(lv_obj_t* content) = 0;

    // Registers an object in the default focus group for this screen's
    // lifetime. FocusList rows register themselves.
    void add_focusable(lv_obj_t* object);

    viewmodel::BaseViewModel& view_model();
    app::AssetManager& assets();

private:
    viewmodel::BaseViewModel& view_model_;
    app::AssetManager& assets_;
    lv_obj_t* root_{nullptr};
    lv_obj_t* content_{nullptr};
    lv_group_t* group_{nullptr};
    std::unique_ptr<view::widgets::TitleBar> title_bar_;
    std::unique_ptr<view::widgets::NavBar> nav_bar_;
    std::vector<lv_obj_t*> focusables_;
};

} // namespace screen
