/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "terminal_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "theme.h"

#include <cctype>
#include <string>

namespace screen {
namespace {

// Cap the streamed log so a chatty command cannot grow memory without bound
// (same policy as ToolModuleScreen).
constexpr std::size_t kMaxLogChars = 64 * 1024;
// Height of the one-line command input; the log takes the rest of the content.
constexpr int32_t kInputHeight = 30;

std::string trim(const std::string& value) {
    std::size_t begin = 0;
    while (begin < value.size() && std::isspace(static_cast<unsigned char>(value[begin]))) {
        ++begin;
    }
    std::size_t end = value.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }
    return value.substr(begin, end - begin);
}

} // namespace

TerminalScreen::TerminalScreen(ShellContext& context)
    : BaseScreen(context.view_model, context.assets), context_(context) {
    init();
}

TerminalScreen::~TerminalScreen() {
    runner_.stop();
}

void TerminalScreen::build_content(lv_obj_t* content) {
    set_title("Terminal");
    set_nav_hints({
        {"ENTER", "Run"},
        {"ESC", "Clear / Back"},
    });

    // A plain label in a scrollable box: a textarea would snap back to its
    // cursor on every size change and fight the live stream (same reasoning
    // as ToolModuleScreen).
    log_box_ = lv_obj_create(content);
    lv_obj_remove_style_all(log_box_);
    lv_obj_set_size(log_box_, LV_PCT(100), view::kContentHeight - kInputHeight);
    lv_obj_align(log_box_, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_pad_all(log_box_, 4, 0);
    lv_obj_set_scroll_dir(log_box_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(log_box_, LV_SCROLLBAR_MODE_AUTO);
    reactive::bind_theme(log_box_, view_model().dark_mode_subject(), reactive::ThemeRole::Surface);

    log_label_ = lv_label_create(log_box_);
    lv_label_set_long_mode(log_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(log_label_, LV_PCT(100));
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(log_label_, font ? font : &lv_font_montserrat_10, 0);
    reactive::bind_theme(log_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_label_set_text(
        log_label_,
        "Type a command and press ENTER to run it in-session.\n"
        "A leading 'sudo ' runs it as root (passwordless sudo on this device).\n"
        "Output streams here live; ESC clears the line, then goes back.\n\n");

    input_ta_ = lv_textarea_create(content);
    lv_obj_set_width(input_ta_, LV_PCT(100));
    lv_obj_set_height(input_ta_, kInputHeight);
    lv_obj_align(input_ta_, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_textarea_set_one_line(input_ta_, true);
    lv_textarea_set_placeholder_text(input_ta_, "command");
    const lv_font_t* input_font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(input_ta_, input_font ? input_font : &lv_font_montserrat_10, 0);
    reactive::bind_theme(input_ta_, view_model().dark_mode_subject(), reactive::ThemeRole::Surface);
    lv_obj_add_event_cb(input_ta_, input_ready_cb, LV_EVENT_READY, this);
    add_focusable(input_ta_);

    // The command line starts focused so typing reaches it immediately.
    lv_group_focus_obj(input_ta_);
}

void TerminalScreen::on_resume() {
    if (input_ta_ && lv_obj_is_valid(input_ta_)) {
        lv_group_focus_obj(input_ta_);
    }
}

void TerminalScreen::on_close() {
    // SIGTERM to the child's process group and join the reader, so leaving
    // the screen never orphans a running command.
    runner_.stop();
}

bool TerminalScreen::handle_back() {
    // ESC first clears a non-empty command line, then lets the shell pop
    // (which stops the child via on_close).
    if (input_ta_ && lv_obj_is_valid(input_ta_) && lv_textarea_get_text(input_ta_)[0] != '\0') {
        lv_textarea_set_text(input_ta_, "");
        lv_group_focus_obj(input_ta_);
        return true;
    }
    return false;
}

view::widgets::HelpContent TerminalScreen::help_content() const {
    view::widgets::HelpContent content;
    content.title = "Terminal";
    content.rows = {
        {"ENTER", "Run the typed command"},
        {"ESC", "Clear the line, then Back"},
        {"HOLD ESC", "Exit app"},
    };
    return content;
}

void TerminalScreen::run_command() {
    const std::string command = trim(lv_textarea_get_text(input_ta_));
    if (command.empty()) {
        return;
    }
    if (runner_.running()) {
        append_log("[already running - wait for it to exit, or ESC to leave]\n");
        return;
    }
    lv_textarea_set_text(input_ta_, "");
    append_log("$ " + command + "\n");

    // The command runs in a plain shell: pipes, quoting and a leading
    // `sudo ` all work exactly as they would in a terminal. ProcessRunner
    // puts the child in its own process group, so stop() (on ESC/back)
    // signals sh and everything it spawned.
    const std::vector<std::string> argv{"sh", "-c", command};
    if (!runner_.start(argv, &TerminalScreen::on_output_trampoline, this)) {
        append_log("[failed to launch]\n");
    }
}

void TerminalScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<TerminalScreen*>(owner)->on_output(text, exited);
}

void TerminalScreen::on_output(const std::string& text, bool exited) {
    append_log(exited ? text + "\n[process exited]" : text);
}

void TerminalScreen::append_log(const std::string& text) {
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
    // Always tail-follow: the terminal log is a live stream.
    lv_obj_scroll_to_y(log_box_, lv_obj_get_scroll_y(log_box_) + lv_obj_get_scroll_bottom(log_box_),
                       LV_ANIM_OFF);
}

void TerminalScreen::input_ready_cb(lv_event_t* event) {
    (void)event;
    auto* self = static_cast<TerminalScreen*>(lv_event_get_user_data(event));
    if (self) {
        self->run_command();
    }
}

std::unique_ptr<screen::BaseScreen> create_terminal_screen(screen::ShellContext& context) {
    return std::make_unique<TerminalScreen>(context);
}

} // namespace screen