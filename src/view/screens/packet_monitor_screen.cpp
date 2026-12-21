/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "packet_monitor_screen.h"

#include "asset_manager.h"
#include "bar_chart.h"
#include "bindings.h"
#include "capabilities.h"
#include "loot.h"
#include "network.h"
#include "theme.h"
#include "wifi_monitor.h"
#include "wifi_packet.h"

#include <algorithm>
#include <cstdio>
#include <cctype>
#include <sstream>
#include <vector>

namespace screen {
namespace {

std::string trim_copy(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

} // namespace

PacketMonitorScreen::PacketMonitorScreen(ModuleContext& context) : ModuleScreen(context) {}

PacketMonitorScreen::~PacketMonitorScreen() {
    stop_module();
}

void PacketMonitorScreen::start_module() {
    if (!platform::binary_exists("tcpdump") || !platform::binary_exists("airmon-ng")) {
        set_state(State::Unavailable, "`tcpdump`/`airmon-ng` not installed (packages: tcpdump, aircrack-ng).");
        return;
    }
    interface_ = platform::pick_monitor_interface();
    if (interface_.empty()) {
        set_state(State::Unavailable,
                  "No dedicated Wi-Fi radio for monitor mode (wlan0 is the uplink and is never switched).");
        return;
    }
    stopped_ = false;
    phase_ = Phase::Idle;
    pending_line_.clear();
    total_frames_ = 0;
    total_bytes_ = 0;
    mgmt_frames_ = 0;
    ctrl_frames_ = 0;
    data_frames_ = 0;
    channel_frames_.clear();
    set_state(State::Running, "");
    phase_ = Phase::Setup;
    if (status_label_) {
        lv_label_set_text(status_label_, ("Starting monitor on " + interface_ + " ...").c_str());
    }
    const std::string script = platform::monitor_start_script(interface_);
    if (!runner_.start({"/bin/sh", "-c", script}, &PacketMonitorScreen::on_output_trampoline, this, {}, true)) {
        set_state(State::Failed, "Could not start monitor setup.");
    }
}

void PacketMonitorScreen::stop_module() {
    if (stopped_) {
        return;
    }
    stopped_ = true;
    if (refresh_timer_) {
        lv_timer_delete(refresh_timer_);
        refresh_timer_ = nullptr;
    }
    runner_.stop();
    hopper_.stop();
    if (total_frames_ > 0) {
        save_summary();
    }
    platform::cleanup_monitor(interface_, monitor_iface_);
    monitor_iface_.clear();
    phase_ = Phase::Idle;
}

void PacketMonitorScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_obj_set_height(status_label_, 14);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    summary_label_ = lv_label_create(module_area);
    lv_obj_set_pos(summary_label_, 4, 15);
    lv_obj_set_width(summary_label_, 312);
    lv_obj_set_height(summary_label_, lv_font_get_line_height(face));
    lv_label_set_long_mode(summary_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(summary_label_, face, 0);
    reactive::bind_theme(summary_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    chart_ = std::make_unique<view::widgets::BarChartWidget>(module_area, 312, 38);
    chart_->build();
    lv_obj_set_pos(chart_->root(), 4, 29);

    text_label_ = lv_label_create(module_area);
    lv_obj_set_pos(text_label_, 4, 69);
    lv_obj_set_width(text_label_, 312);
    lv_obj_set_height(text_label_, 36);
    lv_label_set_long_mode(text_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(text_label_, face, 0);
    reactive::bind_theme(text_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
}

void PacketMonitorScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<PacketMonitorScreen*>(owner)->on_output(text, exited);
}

void PacketMonitorScreen::on_output(const std::string& text, bool exited) {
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
        plan_summary_ = platform::channel_plan_summary(monitor_iface_);
        phase_ = Phase::Capture;
        hopper_.start({"/bin/sh", "-c", platform::channel_hop_script(monitor_iface_)},
                      &PacketMonitorScreen::on_output_trampoline,
                      this,
                      {},
                      true);
        if (!runner_.start({"tcpdump", "-i", monitor_iface_, "-nn", "-l", "-e"},
                           &PacketMonitorScreen::on_output_trampoline,
                           this,
                           {},
                           true)) {
            set_state(State::Failed, "Could not start tcpdump monitor.");
            return;
        }
        refresh_timer_ = lv_timer_create(refresh_timer_cb, 500, this);
        return;
    }
    if (phase_ == Phase::Capture) {
        pending_line_ += text;
        consume_lines();
        if (exited) {
            pending_line_.clear();
        }
    }
}

void PacketMonitorScreen::consume_lines() {
    std::size_t pos = 0;
    while (true) {
        const std::size_t newline = pending_line_.find('\n', pos);
        if (newline == std::string::npos) {
            break;
        }
        const std::string line = trim_copy(pending_line_.substr(pos, newline - pos));
        pos = newline + 1;
        if (line.empty()) {
            continue;
        }
        const model::WifiTcpdumpLine packet = model::parse_tcpdump_80211_line(line);
        if (!packet.valid) {
            continue;
        }
        ++total_frames_;
        if (packet.data) {
            ++data_frames_;
        }
        else if (packet.management) {
            ++mgmt_frames_;
        }
        else {
            ++ctrl_frames_;
        }
        if (packet.channel > 0) {
            ++channel_frames_[packet.channel];
        }
    }
    if (pos > 0) {
        pending_line_.erase(0, pos);
    }
}

void PacketMonitorScreen::refresh_timer_cb(lv_timer_t* timer) {
    auto* self = static_cast<PacketMonitorScreen*>(lv_timer_get_user_data(timer));
    if (self) {
        self->refresh_text();
    }
}

void PacketMonitorScreen::refresh_text() {
    if (phase_ != Phase::Capture || !text_label_) {
        return;
    }
    if (summary_label_) {
        std::ostringstream summary;
        summary << "Frames " << total_frames_ << "   Mgmt " << mgmt_frames_ << "   Ctrl " << ctrl_frames_
                << "   Data " << data_frames_;
        lv_label_set_text(summary_label_, summary.str().c_str());
    }
    std::vector<std::pair<int32_t, uint64_t>> channels(channel_frames_.begin(), channel_frames_.end());
    std::sort(channels.begin(), channels.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    std::vector<float> bars;
    std::ostringstream legend;
    for (std::size_t i = 0; i < channels.size() && i < 12; ++i) {
        bars.push_back(static_cast<float>(channels[i].second));
        if (i != 0) {
            legend << "  ";
        }
        legend << "ch" << channels[i].first << ":" << channels[i].second;
    }
    if (chart_) {
        chart_->set_values(bars);
    }
    lv_label_set_text(text_label_, legend.str().empty() ? "Waiting for 802.11 frames..." : legend.str().c_str());
    if (status_label_) {
        const std::string status = "Monitoring " + monitor_iface_ + " (" + plan_summary_ + ", passive)";
        lv_label_set_text(status_label_, status.c_str());
    }
}

void PacketMonitorScreen::save_summary() {
    if (interface_.empty()) {
        return;
    }
    std::string csv = "metric,value\n";
    csv += "total_frames," + std::to_string(total_frames_) + "\n";
    csv += "mgmt_frames," + std::to_string(mgmt_frames_) + "\n";
    csv += "ctrl_frames," + std::to_string(ctrl_frames_) + "\n";
    csv += "data_frames," + std::to_string(data_frames_) + "\n";
    for (const auto& [channel, count] : channel_frames_) {
        csv += "channel_" + std::to_string(channel) + "," + std::to_string(count) + "\n";
    }
    const std::string path = platform::new_loot_path("wifi", "packet_counters", ".csv");
    platform::write_loot_text(path, csv);
}

std::unique_ptr<ModuleScreen> create_packet_monitor_screen(ModuleContext& context) {
    return std::make_unique<PacketMonitorScreen>(context);
}

} // namespace screen
