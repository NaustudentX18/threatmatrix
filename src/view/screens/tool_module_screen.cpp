/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "tool_module_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "capabilities.h"
#include "theme.h"
#include "ui_const.h"

#include <memory>
#include <string>

namespace screen {
namespace {
// Cap the streamed log so a chatty tool cannot grow memory without bound.
constexpr std::size_t kMaxLogChars = 64 * 1024;
} // namespace

ToolModuleScreen::ToolModuleScreen(ModuleContext& context) : ModuleScreen(context) {}

ToolModuleScreen::~ToolModuleScreen() {
    runner_.stop();
}

void ToolModuleScreen::start_module() {
    const auto& argv = context().descriptor.argv;
    if (argv.empty()) {
        set_state(State::Failed, "This tool has no command defined.");
        return;
    }
    if (!platform::binary_exists(argv[0].c_str())) {
        set_state(State::Unavailable,
                  std::string("`") + argv[0] +
                      "` is not installed on this device. Install it, or drop a script with that "
                      "name into your scripts directory.");
        return;
    }
    if (!runner_.start(argv, &ToolModuleScreen::on_output_trampoline, this, {},
                       context().descriptor.needs_root)) {
        set_state(State::Failed, "Could not start " + argv[0] + ".");
        return;
    }
    set_state(State::Running, "");
}

void ToolModuleScreen::stop_module() {
    runner_.stop();
    append_log("\n[stopped]");
}

void ToolModuleScreen::build_module(lv_obj_t* module_area) {
    // A plain label in a scrollable box: a textarea would snap back to its
    // cursor on every size change and fight manual scrolling.
    log_box_ = lv_obj_create(module_area);
    lv_obj_remove_style_all(log_box_);
    lv_obj_set_size(log_box_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_pad_all(log_box_, 4, 0);
    lv_obj_set_scroll_dir(log_box_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(log_box_, LV_SCROLLBAR_MODE_AUTO);

    log_label_ = lv_label_create(log_box_);
    lv_label_set_long_mode(log_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(log_label_, LV_PCT(100));
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(log_label_, font ? font : &lv_font_montserrat_10, 0);
    reactive::bind_theme(log_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
}

void ToolModuleScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<ToolModuleScreen*>(owner)->on_output(text, exited);
}

void ToolModuleScreen::on_output(const std::string& text, bool exited) {
    append_log(exited ? text + "\n[process exited]" : text);
}

void ToolModuleScreen::append_log(const std::string& text) {
    if (!log_label_ || text.empty()) {
        return;
    }
    // Trim from the front (on a line boundary) so scrollback survives overflow.
    std::string current = lv_label_get_text(log_label_);
    if (current.size() + text.size() > kMaxLogChars) {
        std::size_t cut = current.size() + text.size() - kMaxLogChars + kMaxLogChars / 4;
        if (cut >= current.size()) {
            current.clear();
        }
        else {
            const std::size_t nl = current.find('\n', cut);
            current.erase(0, nl == std::string::npos ? cut : nl + 1);
        }
        lv_label_set_text(log_label_, current.c_str());
    }
    lv_obj_update_layout(log_box_);
    lv_label_ins_text(log_label_, LV_LABEL_POS_LAST, text.c_str());
    lv_obj_update_layout(log_box_);
    // Always tail-follow: the tool log is a live stream.
    lv_obj_scroll_to_y(log_box_, lv_obj_get_scroll_y(log_box_) + lv_obj_get_scroll_bottom(log_box_),
                       LV_ANIM_OFF);
}

std::unique_ptr<ModuleScreen> create_tool_module_screen(ModuleContext& context) {
    return std::make_unique<ToolModuleScreen>(context);
}

} // namespace screen