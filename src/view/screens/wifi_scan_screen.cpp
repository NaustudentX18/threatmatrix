/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "wifi_scan_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "capabilities.h"
#include "focus_list.h"
#include "loot.h"
#include "network.h"
#include "theme.h"
#include "ui_const.h"

#include <algorithm>
#include <cstdio>
#include <sstream>

namespace screen {
namespace {

constexpr std::size_t kMaxOutput = 512 * 1024;

std::string csv_quote(const std::string& value) {
    std::string out = "\"";
    for (char ch : value) {
        if (ch == '"') {
            out += "\"\"";
        }
        else {
            out += ch;
        }
    }
    out += "\"";
    return out;
}

std::string json_escape(const std::string& value) {
    std::string out;
    for (char ch : value) {
        switch (ch) {
        case '"':
            out += "\\\"";
            break;
        case '\\':
            out += "\\\\";
            break;
        case '\n':
            out += "\\n";
            break;
        case '\r':
            out += "\\r";
            break;
        default:
            out += ch;
        }
    }
    return out;
}

} // namespace

WifiScanScreen::WifiScanScreen(ModuleContext& context) : ModuleScreen(context) {
}

WifiScanScreen::~WifiScanScreen() {
    stop_module();
}

void WifiScanScreen::start_module() {
    if (!platform::binary_exists("iw")) {
        set_state(State::Unavailable, "`iw` is not installed. Install it with apt (package: iw).");
        return;
    }
    interface_ = platform::pick_wireless_interface();
    if (!platform::is_valid_interface_name(interface_)) {
        set_state(State::Unavailable, "No wireless interface found in /sys/class/net.");
        return;
    }
    set_state(State::Running, "");
    if (status_label_) {
        lv_label_set_text(status_label_, ("Scanning " + interface_ + " ...").c_str());
    }
    const std::string script = "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; ip link set " +
                               interface_ + " up 2>/dev/null || true; timeout 30 iw dev " + interface_ +
                               " scan 2>&1";
    if (!runner_.start({"/bin/sh", "-c", script}, &WifiScanScreen::on_output_trampoline, this, {}, true)) {
        set_state(State::Failed, "Could not start iw scan.");
    }
}

void WifiScanScreen::stop_module() {
    runner_.stop();
}

void WifiScanScreen::build_module(lv_obj_t* module_area) {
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
    list_->set_on_activate([this](int32_t index) { show_detail(index); });

    detail_label_ = lv_label_create(module_area);
    lv_obj_set_pos(detail_label_, 4, 18);
    lv_obj_set_size(detail_label_, 312, 88);
    lv_label_set_long_mode(detail_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(detail_label_, face, 0);
    reactive::bind_theme(detail_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_obj_add_flag(detail_label_, LV_OBJ_FLAG_HIDDEN);
}

bool WifiScanScreen::handle_back() {
    if (detail_label_ && !lv_obj_has_flag(detail_label_, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_add_flag(detail_label_, LV_OBJ_FLAG_HIDDEN);
        if (list_) {
            lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
            list_->focus_selected();
        }
        return true;
    }
    return false;
}

void WifiScanScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<WifiScanScreen*>(owner)->on_output(text, exited);
}

void WifiScanScreen::on_output(const std::string& text, bool exited) {
    if (output_.size() < kMaxOutput) {
        output_ += text;
    }
    if (!exited) {
        return;
    }
    populate();
}

void WifiScanScreen::populate() {
    aps_ = model::parse_iw_scan(output_);
    std::sort(aps_.begin(), aps_.end(), [](const model::ApInfo& a, const model::ApInfo& b) {
        return a.signal_dbm > b.signal_dbm;
    });
    twins_ = model::detect_evil_twins(aps_);
    if (!list_) {
        return;
    }
    list_->clear();
    for (const auto& ap : aps_) {
        const bool suspicious =
            std::any_of(twins_.begin(), twins_.end(), [&](const model::EvilTwinFinding& f) {
                return f.suspicious_bssid == ap.bssid && f.ssid == ap.ssid;
            });
        const std::string title = ap.ssid.empty() ? "(hidden)" : ap.ssid;
        std::ostringstream value;
        if (ap.channel > 0) {
            value << "ch" << ap.channel << " ";
        }
        value << ap.signal_dbm << "dBm " << ap.security;
        if (ap.wps) {
            value << " WPS";
        }
        if (suspicious) {
            value << " !EVIL TWIN";
        }
        const char* glyph =
            suspicious ? view::ICON_SHIELD : (ap.ssid.empty() ? view::ICON_WIFI_NONE : view::ICON_WIFI_HIGH);
        list_->add_row(title, value.str(), true, glyph);
    }
    if (aps_.empty()) {
        if (status_label_) {
            std::string message = "No access points found";
            if (output_.find("Operation not permitted") != std::string::npos ||
                output_.find("Permission denied") != std::string::npos) {
                message = "Scan failed: permission denied (root required)";
            }
            else if (output_.find("command failed") != std::string::npos ||
                     output_.find("error") != std::string::npos) {
                message = "Scan failed: " + output_.substr(0, 80);
            }
            lv_label_set_text(status_label_, message.c_str());
        }
        return;
    }
    list_->focus_selected();
    save_results();
}

void WifiScanScreen::save_results() {
    std::string csv = "bssid,ssid,channel,freq_mhz,signal_dbm,security,wps\n";
    std::string jsonl;
    for (const auto& ap : aps_) {
        csv += csv_quote(ap.bssid) + "," + csv_quote(ap.ssid) + "," + std::to_string(ap.channel) + "," +
               std::to_string(ap.freq_mhz) + "," + std::to_string(ap.signal_dbm) + "," +
               csv_quote(ap.security) + "," + (ap.wps ? "true" : "false") + "\n";
        jsonl += "{\"bssid\":\"" + json_escape(ap.bssid) + "\",\"ssid\":\"" + json_escape(ap.ssid) +
                 "\",\"channel\":" + std::to_string(ap.channel) +
                 ",\"freq_mhz\":" + std::to_string(ap.freq_mhz) +
                 ",\"signal_dbm\":" + std::to_string(ap.signal_dbm) + ",\"security\":\"" +
                 json_escape(ap.security) + "\",\"wps\":" + (ap.wps ? "true" : "false") + "}\n";
    }
    const std::string csv_path = platform::new_loot_path("wifi", "wifi_scan", ".csv");
    const std::string json_path = platform::new_loot_path("wifi", "wifi_scan", ".jsonl");
    platform::write_loot_text(csv_path, csv);
    platform::write_loot_text(json_path, jsonl);

    if (status_label_) {
        std::string text = std::to_string(aps_.size()) + " APs on " + interface_ + " (saved to Loot)";
        if (!twins_.empty()) {
            text += "  " + std::to_string(twins_.size()) + " suspicious";
        }
        lv_label_set_text(status_label_, text.c_str());
    }
}

void WifiScanScreen::show_detail(int32_t index) {
    if (index < 0 || static_cast<std::size_t>(index) >= aps_.size() || !detail_label_) {
        return;
    }
    const auto& ap = aps_[static_cast<std::size_t>(index)];
    const auto twin = std::find_if(twins_.begin(), twins_.end(), [&](const model::EvilTwinFinding& f) {
        return f.suspicious_bssid == ap.bssid && f.ssid == ap.ssid;
    });
    const std::string extra =
        twin != twins_.end() ? ("\n! EVIL TWIN suspect: secured AP " + twin->secured_bssid) : std::string();
    char buffer[512]{};
    std::snprintf(buffer,
                  sizeof(buffer),
                  "SSID: %s\nBSSID: %s\nChannel: %d  (%d MHz)\nSignal: %d dBm\nSecurity: %s%s%s\nSaved: %s",
                  ap.ssid.empty() ? "(hidden)" : ap.ssid.c_str(),
                  ap.bssid.c_str(),
                  ap.channel,
                  ap.freq_mhz,
                  ap.signal_dbm,
                  ap.security.c_str(),
                  ap.wps ? "  WPS" : "",
                  extra.c_str(),
                  platform::loot_root().c_str());
    lv_label_set_text(detail_label_, buffer);
    lv_obj_remove_flag(detail_label_, LV_OBJ_FLAG_HIDDEN);
    if (list_) {
        lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    }
}

std::unique_ptr<ModuleScreen> create_wifi_scan_screen(ModuleContext& context) {
    return std::make_unique<WifiScanScreen>(context);
}

} // namespace screen
