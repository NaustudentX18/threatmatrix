/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "webui_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "capabilities.h"
#include "loot.h"
#include "network.h"
#include "theme.h"

#include <filesystem>
#include <random>

namespace screen {
namespace {

constexpr int32_t kWebUiPort = 8080;
constexpr std::size_t kMaxLog = 48 * 1024;

std::string random_token() {
    static const char kAlphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    std::random_device device;
    std::string token;
    for (int i = 0; i < 8; ++i) {
        token += kAlphabet[device() % (sizeof(kAlphabet) - 1)];
    }
    return token;
}

} // namespace

WebUiScreen::WebUiScreen(ModuleContext& context) : ModuleScreen(context) {
}

WebUiScreen::~WebUiScreen() {
    stop_module();
}

void WebUiScreen::start_module() {
    if (!platform::binary_exists("python3")) {
        set_state(State::Unavailable, "`python3` is not installed.");
        return;
    }
    std::string script = assets().resolve("scripts/webui.py").string();
    if (!std::filesystem::exists(script)) {
        script = "/usr/share/threatmatrix/scripts/webui.py";
    }
    if (!std::filesystem::exists(script)) {
        set_state(State::Unavailable, "WebUI helper script missing (webui.py).");
        return;
    }
    const std::string loot = platform::ensure_loot_dir("");
    if (loot.empty()) {
        set_state(State::Failed, "Loot directory is not writable.");
        return;
    }
    stopped_ = false;
    output_.clear();
    token_ = random_token();
    const std::string uplink = platform::default_route_interface();
    const std::string ip = platform::local_ipv4_address(uplink);
    url_ =
        "http://" + (ip.empty() ? std::string("<device-ip>") : ip) + ":" + std::to_string(kWebUiPort) + "/";
    set_state(State::Running, "");
    if (!runner_.start({"python3", script, "--loot", loot, "--port", std::to_string(kWebUiPort)},
                       &WebUiScreen::on_output_trampoline,
                       this,
                       token_,
                       true)) {
        set_state(State::Failed, "Could not start WebUI server.");
        return;
    }
    if (status_label_) {
        lv_label_set_text(status_label_, "Starting WebUI (auth token below)...");
    }
    if (url_label_) {
        lv_label_set_text(url_label_, url_.c_str());
    }
    if (token_label_) {
        lv_label_set_text(token_label_, (std::string("Token: ") + token_ + " (user: admin)").c_str());
    }
}

void WebUiScreen::stop_module() {
    if (stopped_) {
        return;
    }
    stopped_ = true;
    runner_.stop();
}

void WebUiScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_label_set_text(status_label_, "Starting WebUI (auth token below)...");

    url_label_ = lv_label_create(module_area);
    lv_obj_set_pos(url_label_, 4, 16);
    lv_obj_set_width(url_label_, 312);
    lv_label_set_long_mode(url_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(url_label_, face, 0);
    reactive::bind_theme_accent_text(url_label_, view_model().accent_subject());
    lv_label_set_text(url_label_, url_.c_str());

    token_label_ = lv_label_create(module_area);
    lv_obj_set_pos(token_label_, 4, 30);
    lv_obj_set_width(token_label_, 312);
    lv_label_set_long_mode(token_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(token_label_, face, 0);
    reactive::bind_theme(token_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_label_set_text(token_label_, (std::string("Token: ") + token_ + " (user: admin)").c_str());

    log_label_ = lv_label_create(module_area);
    lv_obj_set_pos(log_label_, 4, 46);
    lv_obj_set_size(log_label_, 312, 56);
    lv_label_set_long_mode(log_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(log_label_, face, 0);
    reactive::bind_theme(log_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_label_set_text(log_label_, "Requires Python dbus/uinput; stop with ESC.");
}

void WebUiScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<WebUiScreen*>(owner)->on_output(text, exited);
}

void WebUiScreen::on_output(const std::string& text, bool exited) {
    if (stopped_) {
        return;
    }
    if (output_.size() < kMaxLog) {
        output_ += text;
    }
    if (log_label_) {
        lv_label_set_text(log_label_, output_.c_str());
    }
    if (status_label_) {
        if (output_.find("WEBUI READY") != std::string::npos) {
            lv_label_set_text(status_label_, "WebUI running (ESC stop)");
        }
        else if (exited) {
            lv_label_set_text(status_label_, "WebUI stopped");
        }
    }
}

std::unique_ptr<ModuleScreen> create_webui_screen(ModuleContext& context) {
    return std::make_unique<WebUiScreen>(context);
}

} // namespace screen
