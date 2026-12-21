/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "wifi_monitor_screen.h"

#include "asset_manager.h"
#include "bar_chart.h"
#include "bindings.h"
#include "capabilities.h"
#include "focus_list.h"
#include "loot.h"
#include "network.h"
#include "theme.h"
#include "ui_const.h"
#include "wifi_monitor.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <vector>

namespace screen {
namespace {

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

} // namespace

WifiMonitorScreen::WifiMonitorScreen(ModuleContext& context) : ModuleScreen(context) {}

WifiMonitorScreen::~WifiMonitorScreen() {
    stop_module();
}

void WifiMonitorScreen::start_module() {
    if (!platform::binary_exists("airodump-ng") || !platform::binary_exists("iw")) {
        set_state(State::Unavailable, "`airodump-ng`/`iw` not installed (packages: aircrack-ng, iw).");
        return;
    }
    interface_ = platform::pick_monitor_interface();
    if (interface_.empty()) {
        set_state(State::Unavailable,
                  "No dedicated Wi-Fi radio for monitor mode. wlan0 is the active uplink and is "
                  "never switched to monitor by this module; attach wlan1/dongle or set a second "
                  "wireless interface.");
        return;
    }

    stopped_ = false;
    phase_ = Phase::Idle;
    setup_output_.clear();
    capture_output_.clear();
    last_signature_.clear();
    set_state(State::Running, "");

    phase_ = Phase::Setup;
    if (status_label_) {
        lv_label_set_text(status_label_, ("Starting monitor on " + interface_ + " ...").c_str());
    }
    const std::string script = platform::monitor_start_script(interface_);
    if (!runner_.start({"/bin/sh", "-c", script}, &WifiMonitorScreen::on_output_trampoline, this, {}, true)) {
        set_state(State::Failed, "Could not start monitor setup.");
    }
}

void WifiMonitorScreen::stop_module() {
    if (stopped_) {
        return;
    }
    stopped_ = true;
    if (refresh_timer_) {
        lv_timer_delete(refresh_timer_);
        refresh_timer_ = nullptr;
    }
    runner_.stop();
    cleanup_monitor();
    phase_ = Phase::Idle;
}

void WifiMonitorScreen::cleanup_monitor() {
    if (!monitor_iface_.empty() || !interface_.empty()) {
        platform::cleanup_monitor(interface_, monitor_iface_);
    }
    monitor_iface_.clear();
}

void WifiMonitorScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_obj_set_height(status_label_, 14);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    chart_ = std::make_unique<view::widgets::BarChartWidget>(module_area, 312, 20);
    chart_->build();
    lv_obj_set_pos(chart_->root(), 4, 16);

    list_ = std::make_unique<view::widgets::FocusList>(module_area, view_model(), assets(), group());
    list_->build();
    lv_obj_set_height(list_->root(), 68);
    lv_obj_align(list_->root(), LV_ALIGN_TOP_MID, 0, 38);
}

void WifiMonitorScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<WifiMonitorScreen*>(owner)->on_output(text, exited);
}

void WifiMonitorScreen::on_output(const std::string& text, bool exited) {
    if (stopped_) {
        return;
    }
    if (phase_ == Phase::Setup) {
        setup_output_ += text;
        if (!exited) {
            return;
        }
        monitor_iface_ = platform::find_monitor_interface(interface_);
        if (monitor_iface_.empty() || !platform::is_valid_interface_name(monitor_iface_)) {
            if (status_label_) {
                lv_label_set_text(status_label_, "Monitor mode failed (airmon-ng/iw).");
            }
            const std::string detail = "Could not create a monitor interface on " + interface_ +
                                       ". airmon-ng output: " + trim(setup_output_);
            cleanup_monitor();
            set_state(State::Failed, detail.substr(0, 300));
            return;
        }
        start_capture();
        return;
    }
    if (phase_ == Phase::Capture) {
        if (capture_output_.size() < 32 * 1024) {
            capture_output_ += text;
        }
        if (exited && status_label_) {
            const std::string text = "Capture ended";
            lv_label_set_text(status_label_, text.c_str());
        }
    }
}

void WifiMonitorScreen::start_capture() {
    prefix_ = platform::new_loot_prefix("wifi", "monitor");
    if (prefix_.empty()) {
        set_state(State::Failed, "Loot directory is not writable.");
        return;
    }
    phase_ = Phase::Capture;
    if (!runner_.start({"airodump-ng", "--band", "abg", "--output-format", "pcap,csv", "-w", prefix_, monitor_iface_},
                       &WifiMonitorScreen::on_output_trampoline,
                       this,
                       {},
                       true)) {
        set_state(State::Failed, "Could not start airodump-ng.");
        return;
    }
    plan_summary_ = platform::channel_plan_summary(monitor_iface_);
    if (status_label_) {
        lv_label_set_text(status_label_, ("Capturing on " + monitor_iface_ + " (" + plan_summary_ + ") ...").c_str());
    }
    refresh_timer_ = lv_timer_create(refresh_timer_cb, 1000, this);
}

void WifiMonitorScreen::refresh_timer_cb(lv_timer_t* timer) {
    auto* self = static_cast<WifiMonitorScreen*>(lv_timer_get_user_data(timer));
    if (self) {
        self->refresh_snapshot();
    }
}

void WifiMonitorScreen::refresh_snapshot() {
    if (phase_ != Phase::Capture || prefix_.empty()) {
        return;
    }
    const std::string csv_path = prefix_ + "-01.csv";
    std::error_code size_error;
    const auto file_size = std::filesystem::file_size(csv_path, size_error);
    if (size_error) {
        return;
    }
    // airodump-ng rewrites the CSV continuously. Cap the per-tick read so a
    // long capture cannot allocate the whole growing file on every refresh.
    constexpr std::uintmax_t kMaxCsvRead = 512 * 1024;
    const std::size_t to_read = static_cast<std::size_t>(std::min<std::uintmax_t>(file_size, kMaxCsvRead));
    if (to_read == 0) {
        return;
    }
    std::ifstream file(csv_path, std::ios::binary);
    if (!file) {
        return;
    }
    std::string content(to_read, '\0');
    file.read(content.data(), static_cast<std::streamsize>(to_read));
    content.resize(static_cast<std::size_t>(file.gcount()));
    if (content.empty()) {
        return;
    }
    snapshot_ = model::parse_airodump_csv(content);

    std::ostringstream signature;
    signature << snapshot_.access_points.size() << ":" << snapshot_.stations.size() << ":";
    if (!snapshot_.access_points.empty()) {
        signature << snapshot_.access_points.front().bssid;
    }
    if (!snapshot_.stations.empty()) {
        signature << "/" << snapshot_.stations.front().mac;
    }
    const std::string new_signature = signature.str();

    if (status_label_) {
        std::ostringstream status;
        status << "APs " << snapshot_.access_points.size() << "  Clients " << snapshot_.stations.size()
               << "  " << monitor_iface_;
        lv_label_set_text(status_label_, status.str().c_str());
    }
    if (new_signature == last_signature_ || !list_) {
        return;
    }
    last_signature_ = new_signature;
    if (chart_) {
        std::map<int32_t, int32_t> per_channel;
        for (const auto& ap : snapshot_.access_points) {
            if (ap.channel > 0) {
                ++per_channel[ap.channel];
            }
        }
        std::vector<std::pair<int32_t, int32_t>> sorted(per_channel.begin(), per_channel.end());
        std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
        std::vector<float> bars;
        for (std::size_t i = 0; i < sorted.size() && i < 12; ++i) {
            bars.push_back(static_cast<float>(sorted[i].second));
        }
        chart_->set_values(bars);
    }
    const int32_t previous = list_->selected();
    list_->clear();

    constexpr std::size_t kMaxRows = 80;
    std::size_t rows = 0;
    for (const auto& ap : snapshot_.access_points) {
        if (rows++ >= kMaxRows) {
            break;
        }
        std::ostringstream value;
        value << "AP ch" << ap.channel << " " << ap.power << "dBm " << ap.privacy;
        list_->add_row(ap.ssid.empty() ? "(hidden " + ap.bssid + ")" : ap.ssid,
                       value.str(),
                       true,
                       view::ICON_WIFI_HIGH);
    }
    for (const auto& station : snapshot_.stations) {
        if (rows++ >= kMaxRows) {
            break;
        }
        std::ostringstream value;
        value << "client pwr " << station.power << " pkts " << station.packets;
        list_->add_row(station.mac + " " + station.probe, value.str(), true, view::ICON_NET);
    }
    if (rows == 0) {
        list_->add_row("Waiting for 802.11 frames...", "");
    }
    list_->set_selected(previous);
    list_->focus_selected();
}

std::unique_ptr<ModuleScreen> create_wifi_monitor_screen(ModuleContext& context) {
    return std::make_unique<WifiMonitorScreen>(context);
}

} // namespace screen
