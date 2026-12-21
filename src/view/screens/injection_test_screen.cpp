/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "injection_test_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "capabilities.h"
#include "injection_test.h"
#include "loot.h"
#include "network.h"
#include "theme.h"
#include "wifi_monitor.h"

namespace screen {

InjectionTestScreen::InjectionTestScreen(ModuleContext& context) : ModuleScreen(context) {
}

InjectionTestScreen::~InjectionTestScreen() {
    stop_module();
}

void InjectionTestScreen::start_module() {
    if (!platform::binary_exists("aireplay-ng") || !platform::binary_exists("airmon-ng")) {
        set_state(State::Unavailable, "`aireplay-ng`/`airmon-ng` not installed (package: aircrack-ng).");
        return;
    }
    interface_ = platform::pick_monitor_interface();
    if (interface_.empty()) {
        set_state(State::Unavailable,
                  "No dedicated Wi-Fi radio for monitor mode (wlan0 is the uplink and is never switched).");
        return;
    }
    stopped_ = false;
    output_.clear();
    set_state(State::Running, "");
    phase_ = Phase::Setup;
    if (status_label_) {
        lv_label_set_text(status_label_, ("Starting monitor on " + interface_ + " ...").c_str());
    }
    const std::string script = platform::monitor_start_script(interface_);
    if (!runner_.start(
            {"/bin/sh", "-c", script}, &InjectionTestScreen::on_output_trampoline, this, {}, true)) {
        set_state(State::Failed, "Could not start monitor setup.");
    }
}

void InjectionTestScreen::stop_module() {
    if (stopped_) {
        return;
    }
    stopped_ = true;
    runner_.stop();
    platform::cleanup_monitor(interface_, monitor_iface_);
    monitor_iface_.clear();
    phase_ = Phase::Idle;
}

void InjectionTestScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_obj_set_height(status_label_, 14);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    result_label_ = lv_label_create(module_area);
    lv_obj_set_pos(result_label_, 4, 18);
    lv_obj_set_size(result_label_, 312, 88);
    lv_label_set_long_mode(result_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(result_label_, face, 0);
    reactive::bind_theme(result_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
}

void InjectionTestScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<InjectionTestScreen*>(owner)->on_output(text, exited);
}

void InjectionTestScreen::on_output(const std::string& text, bool exited) {
    if (stopped_) {
        return;
    }
    if (phase_ == Phase::Setup) {
        if (!exited) {
            return;
        }
        monitor_iface_ = platform::find_monitor_interface(interface_);
        if (monitor_iface_.empty() || !platform::is_valid_interface_name(monitor_iface_)) {
            platform::cleanup_monitor(interface_, monitor_iface_);
            set_state(State::Failed, "Could not create monitor interface on " + interface_ + ".");
            return;
        }
        phase_ = Phase::Test;
        if (status_label_) {
            lv_label_set_text(status_label_,
                              ("Testing injection on " + monitor_iface_ + " (12s)...").c_str());
        }
        if (!runner_.start({"timeout", "12", "aireplay-ng", "--test", monitor_iface_},
                           &InjectionTestScreen::on_output_trampoline,
                           this,
                           {},
                           true)) {
            set_state(State::Failed, "Could not start aireplay-ng --test.");
            return;
        }
        return;
    }
    if (phase_ == Phase::Test) {
        if (output_.size() < 64 * 1024) {
            output_ += text;
        }
        if (result_label_) {
            lv_label_set_text(result_label_, output_.c_str());
        }
        if (exited) {
            finish_test();
        }
    }
}

void InjectionTestScreen::finish_test() {
    phase_ = Phase::Done;
    const bool ok = model::parse_aireplay_injection_ok(output_);
    const std::string path = platform::new_loot_path("wifi", "injection_test", ".txt");
    platform::write_loot_text(path, output_);
    if (ok) {
        platform::set_wifi_injection_verified(interface_, monitor_iface_);
        platform::capability_monitor().invalidate();
        if (status_label_) {
            const std::string status = "Injection verified on " + interface_;
            lv_label_set_text(status_label_, status.c_str());
        }
        if (result_label_) {
            const std::string text = std::string("SUCCESS: injection is working on ") + monitor_iface_ +
                                     "\nWi-Fi attack modules are now unlocked.\n\n" + output_.substr(0, 300);
            lv_label_set_text(result_label_, text.c_str());
        }
    }
    else {
        // A failed re-test invalidates any earlier success marker so the
        // active-module gate cannot remain unlocked on a stale result.
        platform::clear_wifi_injection_verified();
        platform::capability_monitor().invalidate();
        if (status_label_) {
            lv_label_set_text(status_label_, "Injection NOT verified");
        }
        if (result_label_) {
            const std::string text = std::string("FAILED: aireplay-ng did not report injection working on ") +
                                     monitor_iface_ + ".\n\n" + output_.substr(0, 300);
            lv_label_set_text(result_label_, text.c_str());
        }
    }
    platform::cleanup_monitor(interface_, monitor_iface_);
    monitor_iface_.clear();
}

std::unique_ptr<ModuleScreen> create_injection_test_screen(ModuleContext& context) {
    return std::make_unique<InjectionTestScreen>(context);
}

} // namespace screen
