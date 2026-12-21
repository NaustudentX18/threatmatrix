/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "matrix_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "executable.h"
#include "theme.h"
#include "ui_const.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace screen {
namespace {

constexpr uint32_t kFeedPeriodMs = 150;   // ~6.7 frames/s of spectrum + waterfall
constexpr uint32_t kIwPollPeriodMs = 1000; // 1 Hz RSSI sample
constexpr std::size_t kMaxIwOutput = 4096;

std::string find_wireless_interface() {
    std::error_code error;
    const std::filesystem::path root("/sys/class/net");
    if (!std::filesystem::is_directory(root, error)) {
        return {};
    }
    std::string fallback;
    for (const auto& entry : std::filesystem::directory_iterator(root, error)) {
        if (error) {
            break;
        }
        std::error_code entry_error;
        if (!std::filesystem::exists(entry.path() / "wireless", entry_error) &&
            !std::filesystem::exists(entry.path() / "phy80211", entry_error)) {
            continue;
        }
        const std::string name = entry.path().filename().string();
        if (fallback.empty()) {
            fallback = name;
        }
        int carrier = 0;
        std::ifstream carrier_file(entry.path() / "carrier");
        if ((carrier_file >> carrier) && carrier == 1) {
            return name;
        }
    }
    return fallback;
}

} // namespace

MatrixScreen::MatrixScreen(ModuleContext& context) : ModuleScreen(context) {}

MatrixScreen::~MatrixScreen() {
    stop_module();
}

void MatrixScreen::start_module() {
    interface_ = find_wireless_interface();
    iw_path_ = platform::find_executable("iw");
    iw_available_ = !interface_.empty() && !iw_path_.empty();
    iw_feed_ = model::IwLinkFeed(interface_);

    feed_timer_ = lv_timer_create(feed_timer_cb, kFeedPeriodMs, this);
    if (iw_available_) {
        iw_timer_ = lv_timer_create(iw_timer_cb, kIwPollPeriodMs, this);
    }
    set_state(State::Running, "");
    // First RSSI poll starts once the widgets exist (the LVGL-thread poll
    // timer inside ProcessRunner cannot fire before build_module returns).
    if (iw_available_) {
        start_iw_poll();
    }
}

void MatrixScreen::stop_module() {
    if (feed_timer_) {
        lv_timer_delete(feed_timer_);
        feed_timer_ = nullptr;
    }
    if (iw_timer_) {
        lv_timer_delete(iw_timer_);
        iw_timer_ = nullptr;
    }
    iw_runner_.stop();
}

void MatrixScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    rssi_label_ = lv_label_create(module_area);
    lv_obj_set_pos(rssi_label_, 4, 1);
    lv_obj_set_width(rssi_label_, 214);
    lv_label_set_long_mode(rssi_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(rssi_label_, face, 0);
    reactive::bind_theme(rssi_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    rf_label_ = lv_label_create(module_area);
    lv_label_set_text(rf_label_, "SYNTHETIC RF");
    lv_obj_set_width(rf_label_, 90);
    lv_obj_set_pos(rf_label_, 226, 1);
    lv_obj_set_style_text_align(rf_label_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(rf_label_, face, 0);
    lv_obj_set_style_text_color(rf_label_, lv_color_hex(view::color::kAccentOrange), 0);
    lv_obj_set_style_bg_color(rf_label_, lv_color_hex(0x1b0a3f), 0);
    lv_obj_set_style_bg_opa(rf_label_, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(rf_label_, 4, 0);
    lv_obj_set_style_pad_hor(rf_label_, 4, 0);
    lv_obj_set_style_pad_ver(rf_label_, 1, 0);

    rssi_chart_ = std::make_unique<view::widgets::RssiChart>(module_area, 312, 18, view_model().accent_subject());
    rssi_chart_->build();
    lv_obj_set_pos(rssi_chart_->root(), 4, 13);

    spectrum_ = std::make_unique<view::widgets::SpectrumWidget>(module_area, 312, 31);
    spectrum_->build();
    lv_obj_set_pos(spectrum_->root(), 4, 33);

    waterfall_ = std::make_unique<view::widgets::WaterfallWidget>(module_area, 312, 44);
    waterfall_->build();
    lv_obj_set_pos(waterfall_->root(), 4, 65);

    refresh_rssi_label();
}

void MatrixScreen::feed_timer_cb(lv_timer_t* timer) {
    auto* self = static_cast<MatrixScreen*>(lv_timer_get_user_data(timer));
    if (self) {
        self->tick_feed();
    }
}

void MatrixScreen::tick_feed() {
    if (!spectrum_ && !waterfall_) {
        return;
    }
    synthetic_.read_samples(sample_buffer_);
    const std::vector<float>& bins = pipeline_.process(sample_buffer_);
    if (spectrum_) {
        spectrum_->set_frame(bins);
    }
    if (waterfall_) {
        waterfall_->push_frame(bins);
    }
}

void MatrixScreen::iw_timer_cb(lv_timer_t* timer) {
    auto* self = static_cast<MatrixScreen*>(lv_timer_get_user_data(timer));
    if (self) {
        self->tick_iw();
    }
}

void MatrixScreen::tick_iw() {
    if (iw_available_ && !iw_runner_.running()) {
        start_iw_poll();
    }
}

void MatrixScreen::start_iw_poll() {
    iw_accum_.clear();
    iw_runner_.start({iw_path_, "dev", interface_, "link"}, &MatrixScreen::iw_output_trampoline, this);
}

void MatrixScreen::iw_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<MatrixScreen*>(owner)->on_iw_update(text, exited);
}

void MatrixScreen::on_iw_update(const std::string& text, bool exited) {
    if (iw_accum_.size() < kMaxIwOutput) {
        iw_accum_ += text;
    }
    if (!exited) {
        return;
    }

    iw_feed_.ingest(iw_accum_);
    model::RssiReading reading;
    has_link_ = iw_feed_.read_rssi(reading);
    if (has_link_) {
        last_ssid_ = reading.ssid;
        last_dbm_ = reading.signal_dbm;
        if (rssi_chart_) {
            rssi_chart_->add_sample(reading.signal_dbm);
        }
    }
    refresh_rssi_label();
}

void MatrixScreen::refresh_rssi_label() {
    if (!rssi_label_) {
        return;
    }
    std::string text;
    if (iw_path_.empty()) {
        text = "RSSI --  iw not installed";
    }
    else if (interface_.empty()) {
        text = "RSSI --  no wireless interface";
    }
    else if (!has_link_) {
        text = "RSSI --  no link on " + interface_;
    }
    else {
        char buffer[96]{};
        std::snprintf(buffer,
                      sizeof(buffer),
                      "RSSI %d dBm  %.20s",
                      last_dbm_,
                      last_ssid_.empty() ? interface_.c_str() : last_ssid_.c_str());
        text = buffer;
    }
    lv_label_set_text(rssi_label_, text.c_str());
}

std::unique_ptr<ModuleScreen> create_matrix_screen(ModuleContext& context) {
    return std::make_unique<MatrixScreen>(context);
}

} // namespace screen
