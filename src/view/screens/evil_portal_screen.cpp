/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "evil_portal_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "capabilities.h"
#include "loot.h"
#include "network.h"
#include "theme.h"
#include "wifi_monitor.h"

#include <filesystem>

namespace screen {
namespace {
constexpr std::size_t kMaxLog = 48 * 1024;
} // namespace

EvilPortalScreen::EvilPortalScreen(ModuleContext& context) : ModuleScreen(context) {}

EvilPortalScreen::~EvilPortalScreen() {
    stop_module();
}

void EvilPortalScreen::start_module() {
    if (!platform::binary_exists("python3") || !platform::binary_exists("hostapd") ||
        !platform::binary_exists("dnsmasq")) {
        set_state(State::Unavailable, "Needs python3, hostapd and dnsmasq.");
        return;
    }
    interface_ = platform::pick_monitor_interface();
    if (interface_.empty()) {
        set_state(State::Unavailable,
                  "No dedicated Wi-Fi radio for AP mode (wlan0 is the uplink and is never switched).");
        return;
    }
    std::string script = assets().resolve("scripts/evil_portal.py").string();
    if (!std::filesystem::exists(script)) {
        script = "/usr/share/threatmatrix/scripts/evil_portal.py";
    }
    if (!std::filesystem::exists(script)) {
        set_state(State::Unavailable, "Portal helper script missing (evil_portal.py).");
        return;
    }
    loot_dir_ = platform::ensure_loot_dir("portal");
    if (loot_dir_.empty()) {
        set_state(State::Failed, "Loot directory is not writable.");
        return;
    }
    stopped_ = false;
    output_.clear();
    set_state(State::Running, "");
    if (status_label_) {
        lv_label_set_text(status_label_, ("Starting AP on " + interface_ + " ...").c_str());
    }
    if (!runner_.start({"python3", script, "--iface", interface_, "--ssid", "Free WiFi", "--channel", "6",
                        "--loot", loot_dir_},
                       &EvilPortalScreen::on_output_trampoline,
                       this,
                       {},
                       true)) {
        set_state(State::Failed, "Could not start portal helper.");
    }
}

void EvilPortalScreen::stop_module() {
    if (stopped_) {
        return;
    }
    stopped_ = true;
    runner_.stop();
    platform::cleanup_ap(interface_);
}

void EvilPortalScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_obj_set_height(status_label_, 14);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    log_box_ = lv_obj_create(module_area);
    lv_obj_remove_style_all(log_box_);
    lv_obj_set_pos(log_box_, 2, 16);
    lv_obj_set_size(log_box_, 316, 92);
    lv_obj_set_style_pad_all(log_box_, 2, 0);
    lv_obj_set_scroll_dir(log_box_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(log_box_, LV_SCROLLBAR_MODE_AUTO);

    log_label_ = lv_label_create(log_box_);
    lv_label_set_long_mode(log_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(log_label_, LV_PCT(100));
    lv_obj_set_style_text_font(log_label_, face, 0);
    reactive::bind_theme(log_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
}

void EvilPortalScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<EvilPortalScreen*>(owner)->on_output(text, exited);
}

void EvilPortalScreen::on_output(const std::string& text, bool exited) {
    if (stopped_) {
        return;
    }
    if (output_.size() < 64 * 1024) {
        output_ += text;
    }
    append_log(text);
    if (output_.find("EVIL PORTAL ACTIVE") != std::string::npos && status_label_) {
        const std::string status = "Portal active: Free WiFi (" + interface_ + ")";
        lv_label_set_text(status_label_, status.c_str());
    }
    if (exited && status_label_) {
        lv_label_set_text(status_label_, "Portal stopped");
    }
}

void EvilPortalScreen::append_log(const std::string& text) {
    if (!log_label_ || !log_box_ || text.empty()) {
        return;
    }
    std::string current = lv_label_get_text(log_label_);
    if (current.size() + text.size() > kMaxLog) {
        lv_label_set_text(log_label_, "");
    }
    lv_label_ins_text(log_label_, LV_LABEL_POS_LAST, text.c_str());
    lv_obj_update_layout(log_box_);
    lv_obj_scroll_to_y(log_box_, lv_obj_get_scroll_y(log_box_) + lv_obj_get_scroll_bottom(log_box_), LV_ANIM_OFF);
}

std::unique_ptr<ModuleScreen> create_evil_portal_screen(ModuleContext& context) {
    return std::make_unique<EvilPortalScreen>(context);
}

} // namespace screen
