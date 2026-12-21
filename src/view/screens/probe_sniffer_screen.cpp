/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "probe_sniffer_screen.h"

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
#include "wifi_packet.h"

#include <algorithm>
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

std::string csv_quote(const std::string& value) {
    std::string out = "\"";
    for (char ch : value) {
        out += (ch == '"') ? std::string("\"\"") : std::string(1, ch);
    }
    out += "\"";
    return out;
}

} // namespace

ProbeSnifferScreen::ProbeSnifferScreen(ModuleContext& context) : ModuleScreen(context) {}

ProbeSnifferScreen::~ProbeSnifferScreen() {
    stop_module();
}

void ProbeSnifferScreen::start_module() {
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
    clients_.clear();
    pending_line_.clear();
    signature_.clear();
    loot_path_ = platform::new_loot_path("wifi", "probes", ".csv");
    set_state(State::Running, "");
    phase_ = Phase::Setup;
    if (status_label_) {
        lv_label_set_text(status_label_, ("Starting monitor on " + interface_ + " ...").c_str());
    }
    const std::string script = platform::monitor_start_script(interface_);
    if (!runner_.start({"/bin/sh", "-c", script}, &ProbeSnifferScreen::on_output_trampoline, this, {}, true)) {
        set_state(State::Failed, "Could not start monitor setup.");
    }
}

void ProbeSnifferScreen::stop_module() {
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
    if (!clients_.empty()) {
        save_csv();
    }
    platform::cleanup_monitor(interface_, monitor_iface_);
    monitor_iface_.clear();
    phase_ = Phase::Idle;
}

void ProbeSnifferScreen::build_module(lv_obj_t* module_area) {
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

void ProbeSnifferScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<ProbeSnifferScreen*>(owner)->on_output(text, exited);
}

void ProbeSnifferScreen::on_output(const std::string& text, bool exited) {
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
        if (status_label_) {
            lv_label_set_text(status_label_, ("Sniffing probes on " + monitor_iface_ + " (" + plan_summary_ + ") ...").c_str());
        }
        hopper_.start({"/bin/sh", "-c", platform::channel_hop_script(monitor_iface_)},
                      &ProbeSnifferScreen::on_output_trampoline,
                      this,
                      {},
                      true);
        if (!runner_.start({"tcpdump", "-i", monitor_iface_, "-nn", "-l", "-e", "type", "mgt",
                            "subtype", "probe-req"},
                           &ProbeSnifferScreen::on_output_trampoline,
                           this,
                           {},
                           true)) {
            set_state(State::Failed, "Could not start tcpdump capture.");
            return;
        }
        refresh_timer_ = lv_timer_create(refresh_timer_cb, 1000, this);
        return;
    }
    if (phase_ == Phase::Capture) {
        pending_line_ += text;
        consume_lines(false);
        if (exited) {
            consume_lines(true);
        }
    }
}

void ProbeSnifferScreen::consume_lines(bool flush) {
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
        if (!packet.valid || packet.sa.empty()) {
            continue;
        }
        const std::string& mac = packet.sa;
        const std::string& ssid = packet.ssid;
        const int32_t rssi = packet.rssi;
        auto it = std::find_if(clients_.begin(), clients_.end(), [&](const Client& c) { return c.mac == mac; });
        if (it == clients_.end()) {
            if (clients_.size() < 256) {
                clients_.push_back(Client{mac, ssid, rssi, 1});
            }
        }
        else {
            if (!ssid.empty()) {
                it->ssid = ssid;
            }
            it->rssi = rssi;
            ++it->count;
        }
    }
    if (pos > 0) {
        pending_line_.erase(0, pos);
    }
    if (flush) {
        pending_line_.clear();
    }
}

void ProbeSnifferScreen::refresh_timer_cb(lv_timer_t* timer) {
    auto* self = static_cast<ProbeSnifferScreen*>(lv_timer_get_user_data(timer));
    if (self) {
        self->refresh_list();
    }
}

void ProbeSnifferScreen::refresh_list() {
    if (phase_ != Phase::Capture || !list_) {
        return;
    }
    std::ostringstream signature;
    signature << clients_.size() << ":";
    for (const auto& client : clients_) {
        signature << client.mac << "=" << client.count << ";";
    }
    const std::string next_signature = signature.str();
    if (next_signature != signature_) {
        signature_ = next_signature;
        std::sort(clients_.begin(), clients_.end(), [](const Client& a, const Client& b) {
            return a.count > b.count;
        });
        if (chart_) {
            std::vector<float> bars;
            for (std::size_t i = 0; i < clients_.size() && i < 12; ++i) {
                bars.push_back(static_cast<float>(clients_[i].count));
            }
            chart_->set_values(bars);
        }
        const int32_t previous = list_->selected();
        list_->clear();
        for (const auto& client : clients_) {
            const std::string title = client.mac + " " + (client.ssid.empty() ? "*" : client.ssid);
            std::ostringstream value;
            value << client.count << " probes " << client.rssi << "dBm";
            list_->add_row(title, value.str(), true, view::ICON_RADAR);
        }
        if (clients_.empty()) {
            list_->add_row("Waiting for probe requests...", "");
        }
        list_->set_selected(previous);
        list_->focus_selected();
        save_csv();
    }
    if (status_label_) {
        const std::string status = clients_.empty()
                                       ? ("Listening on " + monitor_iface_ + " (" + plan_summary_ + ") ...")
                                       : (std::to_string(clients_.size()) + " clients " + monitor_iface_ +
                                          " (" + plan_summary_ + ", Loot)");
        lv_label_set_text(status_label_, status.c_str());
    }
}

void ProbeSnifferScreen::save_csv() {
    if (loot_path_.empty()) {
        return;
    }
    std::string csv = "mac,ssid,rssi_dbm,probe_count\n";
    for (const auto& client : clients_) {
        csv += csv_quote(client.mac) + "," + csv_quote(client.ssid) + "," + std::to_string(client.rssi) + "," +
               std::to_string(client.count) + "\n";
    }
    platform::write_loot_text(loot_path_, csv);
}

std::unique_ptr<ModuleScreen> create_probe_sniffer_screen(ModuleContext& context) {
    return std::make_unique<ProbeSnifferScreen>(context);
}

} // namespace screen
