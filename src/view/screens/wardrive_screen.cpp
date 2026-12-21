/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "wardrive_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "capabilities.h"
#include "focus_list.h"
#include "loot.h"
#include "network.h"
#include "theme.h"
#include "wardrive_format.h"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <sstream>

namespace screen {
namespace {

std::string csv_quote(const std::string& value) {
    std::string out = "\"";
    for (char ch : value) {
        out += (ch == '"') ? std::string("\"\"") : std::string(1, ch);
    }
    out += "\"";
    return out;
}

std::string iso_time() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    char buffer[32]{};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &local);
    return buffer;
}

} // namespace

WardriveScreen::WardriveScreen(ModuleContext& context) : ModuleScreen(context) {
}

WardriveScreen::~WardriveScreen() {
    stop_module();
}

void WardriveScreen::start_module() {
    if (!platform::binary_exists("iw")) {
        set_state(State::Unavailable, "`iw` not installed.");
        return;
    }
    interface_ = platform::pick_wireless_interface();
    if (interface_.empty()) {
        set_state(State::Unavailable, "No wireless interface found.");
        return;
    }
    scan_output_.clear();
    gps_output_.clear();
    aps_.clear();
    fix_ = model::GpsFix{};
    saved_path_.clear();
    set_state(State::Running, "");
    phase_ = Phase::Scan;
    if (status_label_) {
        lv_label_set_text(status_label_, ("Scanning " + interface_ + " ...").c_str());
    }
    const std::string script = "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; ip link set " +
                               interface_ + " up 2>/dev/null || true; timeout 30 iw dev " + interface_ +
                               " scan 2>&1";
    if (!runner_.start({"/bin/sh", "-c", script}, &WardriveScreen::on_output_trampoline, this, {}, true)) {
        set_state(State::Failed, "Could not start iw scan.");
    }
}

void WardriveScreen::stop_module() {
    runner_.stop();
}

void WardriveScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_obj_set_height(status_label_, 14);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    list_ = std::make_unique<view::widgets::FocusList>(module_area, view_model(), assets(), group());
    list_->build();
    lv_obj_set_height(list_->root(), 92);
    lv_obj_align(list_->root(), LV_ALIGN_TOP_MID, 0, 16);
}

void WardriveScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<WardriveScreen*>(owner)->on_output(text, exited);
}

void WardriveScreen::on_output(const std::string& text, bool exited) {
    if (phase_ == Phase::Scan) {
        if (scan_output_.size() < 512 * 1024) {
            scan_output_ += text;
        }
        if (exited) {
            aps_ = model::parse_iw_scan(scan_output_);
            start_gps();
        }
        return;
    }
    if (phase_ == Phase::Gps) {
        if (gps_output_.size() < 64 * 1024) {
            gps_output_ += text;
        }
        if (exited) {
            fix_ = model::parse_gpsd_output(gps_output_);
            finish();
        }
    }
}

void WardriveScreen::start_gps() {
    phase_ = Phase::Gps;
    if (status_label_) {
        lv_label_set_text(status_label_, "Querying GPS (gpsd) for 2s ...");
    }
    const std::string script =
        "printf '%s\\n' '?WATCH={\"enable\":true,\"json\":true}' | timeout 2 nc 127.0.0.1 2947 2>/dev/null";
    if (!runner_.start({"/bin/sh", "-c", script}, &WardriveScreen::on_output_trampoline, this)) {
        fix_ = model::GpsFix{};
        finish();
    }
}

void WardriveScreen::finish() {
    phase_ = Phase::Done;
    std::sort(aps_.begin(), aps_.end(), [](const model::ApInfo& a, const model::ApInfo& b) {
        return a.signal_dbm > b.signal_dbm;
    });
    const std::string timestamp = iso_time();
    std::string csv = "bssid,ssid,security,channel,freq_mhz,signal_dbm,lat,lon,alt,gps_fixed,timestamp\n";
    for (const auto& ap : aps_) {
        char coords[96]{};
        std::snprintf(coords,
                      sizeof(coords),
                      "%.6f,%.6f,%.1f,%s",
                      fix_.valid ? fix_.lat : 0.0,
                      fix_.valid ? fix_.lon : 0.0,
                      fix_.valid ? fix_.alt : 0.0,
                      fix_.valid ? "true" : "false");
        csv += csv_quote(ap.bssid) + "," + csv_quote(ap.ssid) + "," + csv_quote(ap.security) + "," +
               std::to_string(ap.channel) + "," + std::to_string(ap.freq_mhz) + "," +
               std::to_string(ap.signal_dbm) + "," + coords + "," + timestamp + "\n";
    }
    saved_path_ = platform::new_loot_path("wifi", "wardrive", ".csv");
    platform::write_loot_text(saved_path_, csv);
    if (fix_.valid) {
        const std::string wigle = model::format_wigle_csv(aps_, fix_, timestamp);
        const std::string gpx = model::format_gpx(aps_, fix_, timestamp);
        if (!wigle.empty()) {
            platform::write_loot_text(platform::new_loot_path("wifi", "wardrive_wigle", ".csv"), wigle);
        }
        if (!gpx.empty()) {
            platform::write_loot_text(platform::new_loot_path("wifi", "wardrive", ".gpx"), gpx);
        }
    }
    if (list_) {
        list_->clear();
        for (const auto& ap : aps_) {
            std::ostringstream value;
            value << "ch" << ap.channel << " " << ap.signal_dbm << "dBm";
            list_->add_row(ap.ssid.empty() ? "(hidden " + ap.bssid + ")" : ap.ssid, value.str());
        }
        if (aps_.empty()) {
            list_->add_row("(no APs found)", "");
        }
        list_->focus_selected();
    }
    if (status_label_) {
        const std::string status = std::to_string(aps_.size()) + " APs " +
                                   (fix_.valid ? "GPS fix (CSV+WiGLE+GPX saved)" : "untagged (CSV saved)");
        lv_label_set_text(status_label_, status.c_str());
    }
}

std::unique_ptr<ModuleScreen> create_wardrive_screen(ModuleContext& context) {
    return std::make_unique<WardriveScreen>(context);
}

} // namespace screen
