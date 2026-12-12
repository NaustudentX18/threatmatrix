/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "first_run_screen.h"

#include "asset_manager.h"
#include "bindings.h"

namespace screen {

FirstRunScreen::FirstRunScreen(ShellContext& context, std::function<void()> on_acknowledge)
    : BaseScreen(context.view_model, context.assets), context_(context),
      on_acknowledge_(std::move(on_acknowledge)) {
    init();
}

void FirstRunScreen::build_content(lv_obj_t* content) {
    set_title("Authorized use");
    set_nav_hints({
        {"ENTER", "Acknowledge"},
        {"ESC", "Exit"},
    });

    auto* notice = lv_label_create(content);
    lv_label_set_long_mode(notice, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(notice, 300);
    lv_obj_align(notice, LV_ALIGN_TOP_MID, 0, 4);
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(notice, font ? font : &lv_font_montserrat_10, 0);
    lv_label_set_text(notice,
                      "Use only on systems you own or are authorized to test. "
                      "Transmitting modules stay locked until the hardware is detected and you "
                      "confirm authorization for the session. Captures stay on this device.");
    reactive::bind_theme(notice, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    auto* row_holder = lv_obj_create(content);
    lv_obj_remove_style_all(row_holder);
    lv_obj_set_size(row_holder, LV_PCT(100), 26);
    lv_obj_align(row_holder, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_clear_flag(row_holder, LV_OBJ_FLAG_SCROLLABLE);

    list_ = std::make_unique<view::widgets::FocusList>(row_holder, view_model(), assets());
    list_->build();
    list_->add_row("I am authorized to use this tool");
    list_->set_on_activate([this](int32_t) {
        if (on_acknowledge_) {
            on_acknowledge_();
        }
        context_.navigator.pop();
    });
    list_->focus_selected();
}

bool FirstRunScreen::handle_back() {
    // Refusing the notice is a refusal to use the tool.
    view_model().request_quit();
    return true;
}

void FirstRunScreen::on_resume() {
    if (list_) {
        list_->focus_selected();
    }
}

} // namespace screen
