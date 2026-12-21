/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "pin_lock_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "settings_store.h"
#include "sha256.h"
#include "theme.h"

#include <string>

namespace screen {

PinLockScreen::PinLockScreen(ShellContext& context)
    : BaseScreen(context.view_model, context.assets), context_(context) {
    init();
}

void PinLockScreen::build_content(lv_obj_t* content) {
    set_title("Locked");
    set_nav_hints({
        {"ENTER", "Unlock"},
    });

    const lv_font_t* font = assets().load_standard_font(12, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_12;

    auto* prompt = lv_label_create(content);
    lv_label_set_text(prompt, "Enter 4-digit PIN");
    lv_obj_set_style_text_font(prompt, face, 0);
    lv_obj_align(prompt, LV_ALIGN_TOP_MID, 0, 14);
    reactive::bind_theme(prompt, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    input_ = lv_textarea_create(content);
    lv_obj_set_width(input_, 140);
    lv_obj_set_height(input_, 32);
    lv_obj_align(input_, LV_ALIGN_CENTER, 0, 4);
    lv_textarea_set_one_line(input_, true);
    lv_textarea_set_password_mode(input_, true);
    lv_textarea_set_max_length(input_, 4);
    lv_textarea_set_accepted_chars(input_, "0123456789");
    lv_obj_add_event_cb(input_, ready_cb, LV_EVENT_READY, this);
    lv_group_add_obj(group(), input_);

    message_ = lv_label_create(content);
    lv_label_set_text(message_, "");
    lv_obj_set_style_text_font(message_, assets().load_standard_font(10, app::StandardFontWeight::Regular),
                               0);
    lv_obj_align(message_, LV_ALIGN_BOTTOM_MID, 0, -8);
    reactive::bind_theme(message_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
}

void PinLockScreen::on_open() {
    if (input_) {
        lv_group_focus_obj(input_);
    }
}

bool PinLockScreen::handle_back() {
    return true; // cannot escape the lock with short ESC
}

void PinLockScreen::ready_cb(lv_event_t* event) {
    auto* self = static_cast<PinLockScreen*>(lv_event_get_user_data(event));
    if (self) {
        self->submit();
    }
}

void PinLockScreen::submit() {
    if (!input_ || !context_.settings.settings().pin_enabled) {
        context_.navigator.pop();
        return;
    }
    const std::string pin = lv_textarea_get_text(input_);
    const auto& settings = context_.settings.settings();
    const std::string expected = model::sha256_hex(settings.pin_salt + ":" + pin);
    if (pin.size() == 4 && expected == settings.pin_hash) {
        context_.navigator.pop();
        return;
    }
    if (message_) {
        lv_label_set_text(message_, "Wrong PIN");
    }
    lv_textarea_set_text(input_, "");
    lv_group_focus_obj(input_);
}

} // namespace screen
