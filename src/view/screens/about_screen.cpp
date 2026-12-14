/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "about_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "module_registry.h"
#include "theme.h"

#include <string>

#ifndef APP_VERSION
#define APP_VERSION "0.0.0"
#endif

namespace screen {
namespace {

// One key press scrolls about one line of the 10 px body font.
constexpr int32_t kScrollStep = 14;
constexpr int32_t kTextWidth = view::kScreenWidth - 12;

std::string armed_modules_line() {
    std::string titles;
    for (const auto& category : model::module_catalog()) {
        for (const auto& module : category.modules) {
            if (!module.active) {
                continue;
            }
            if (!titles.empty()) {
                titles += ", ";
            }
            titles += module.title;
        }
    }
    return titles.empty() ? "Armed modules: none in this build." : "Armed modules: " + titles + ".";
}

std::string about_text() {
    std::string text;
    text += "Threat Matrix " APP_VERSION "\n";
    text += "Cardputer Zero port of the HaleHound-CYD wireless audit suite.\n";
    text += "Independent reimplementation on the Linux radio stack; not the official HaleHound firmware.\n";
    text += "\n";
    text += "Portions derived from HaleHound-CYD, Copyright (c) 2026 Jesse C. Hale (MIT)\n";
    text += "Portions derived from ESP32-DIV, Copyright (c) 2023 CiferTech (MIT)\n";
    text += "Scaffolding derived from the CardputerZero Template, Copyright (c) 2026 M5Stack Technology CO LTD (MIT)\n";
    text += "\n";
    text += armed_modules_line() + "\n";
    text += "Regulatory e-label / FCC ID: not encoded in this build; see the label on the device and M5Stack product documentation.\n";
    text += "Use only on systems you own or are authorized to test.";
    return text;
}

} // namespace

AboutScreen::AboutScreen(ShellContext& context)
    : BaseScreen(context.view_model, context.assets), context_(context) {
    init();
}

void AboutScreen::build_content(lv_obj_t* content) {
    set_title("About");
    set_nav_hints({
        {"F/X", "Scroll"},
        {"ESC", "Back"},
    });

    scroller_ = lv_obj_create(content);
    lv_obj_remove_style_all(scroller_);
    lv_obj_set_size(scroller_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_pad_all(scroller_, 6, 0);
    lv_obj_set_scroll_dir(scroller_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(scroller_, LV_SCROLLBAR_MODE_AUTO);
    reactive::bind_theme(scroller_, view_model().dark_mode_subject(), reactive::ThemeRole::Surface);

    auto* text = lv_label_create(scroller_);
    const std::string body = about_text();
    lv_label_set_text(text, body.c_str());
    lv_label_set_long_mode(text, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(text, kTextWidth);
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(text, font ? font : &lv_font_montserrat_10, 0);
    reactive::bind_theme(text, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    add_focusable(scroller_);
    lv_obj_add_event_cb(scroller_, key_cb, LV_EVENT_KEY, this);
    focus_text();
}

void AboutScreen::on_resume() {
    focus_text();
}

void AboutScreen::focus_text() {
    if (scroller_ && lv_obj_is_valid(scroller_)) {
        lv_group_focus_obj(scroller_);
    }
}

void AboutScreen::key_cb(lv_event_t* event) {
    auto* self = static_cast<AboutScreen*>(lv_event_get_user_data(event));
    if (!self || !self->scroller_ || !lv_obj_is_valid(self->scroller_)) {
        return;
    }

    const uint32_t key = lv_event_get_key(event);
    if (key == LV_KEY_UP) {
        lv_obj_scroll_by(self->scroller_, 0, kScrollStep, LV_ANIM_OFF);
    }
    else if (key == LV_KEY_DOWN) {
        lv_obj_scroll_by(self->scroller_, 0, -kScrollStep, LV_ANIM_OFF);
    }
}

} // namespace screen
