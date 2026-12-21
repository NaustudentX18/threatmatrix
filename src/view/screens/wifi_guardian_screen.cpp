/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "wifi_guardian_screen.h"

#include "asset_manager.h"
#include "bar_chart.h"
#include "bindings.h"
#include "capabilities.h"
#include "focus_list.h"
#include "loot.h"
#include "scheduler.h"
#include "network.h"
#include "theme.h"
#include "toast.h"
#include "ui_const.h"
#include "wifi_monitor.h"
#include "wifi_packet.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <thread>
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
    return "\"" + value + "\"";
}

} // namespace

WifiGuardianScreen::WifiGuardianScreen(ModuleContext& context) : ModuleScreen(context) {
}

WifiGuardianScreen::~WifiGuardianScreen() {
    stop_module();
}

void WifiGuardianScreen::start_module() {
    if (!platform::binary_exists("tcpdump") || !platform::binary_exists("airmon-ng")) {
        set_state(State::Unavailable,
                  "`tcpdump`/`airmon-ng` not installed (packages: tcpdump, aircrack-ng).");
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
    alerts_.clear();
    previous_totals_.clear();
    flood_notified_.clear();
    pending_line_.clear();
    signature_.clear();
    total_deauth_ = 0;
    total_disassoc_ = 0;
    loot_path_ = platform::new_loot_path("wifi", "guardian_alerts", ".csv");
    set_state(State::Running, "");
    phase_ = Phase::Setup;
    if (status_label_) {
        lv_label_set_text(status_label_, ("Starting monitor on " + interface_ + " ...").c_str());
    }
    const std::string script = platform::monitor_start_script(interface_);
    if (!runner_.start(
            {"/bin/sh", "-c", script}, &WifiGuardianScreen::on_output_trampoline, this, {}, true)) {
        set_state(State::Failed, "Could not start monitor setup.");
    }
}

void WifiGuardianScreen::stop_module() {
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
    if (!alerts_.empty()) {
        save_csv();
    }
    platform::cleanup_monitor(interface_, monitor_iface_);
    monitor_iface_.clear();
    phase_ = Phase::Idle;
}

void WifiGuardianScreen::build_module(lv_obj_t* module_area) {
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

    toast_ = std::make_unique<view::widgets::Toast>(root(), view_model(), assets());
    toast_->build();
}

void WifiGuardianScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<WifiGuardianScreen*>(owner)->on_output(text, exited);
}

void WifiGuardianScreen::on_output(const std::string& text, bool exited) {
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
            lv_label_set_text(
                status_label_,
                ("Guardian watching " + monitor_iface_ + " (" + plan_summary_ + ") ...").c_str());
        }
        hopper_.start({"/bin/sh", "-c", platform::channel_hop_script(monitor_iface_)},
                      &WifiGuardianScreen::on_output_trampoline,
                      this,
                      {},
                      true);
        if (!runner_.start({"tcpdump",
                            "-i",
                            monitor_iface_,
                            "-nn",
                            "-l",
                            "-e",
                            "type",
                            "mgt",
                            "subtype",
                            "deauth",
                            "or",
                            "type",
                            "mgt",
                            "subtype",
                            "disassoc"},
                           &WifiGuardianScreen::on_output_trampoline,
                           this,
                           {},
                           true)) {
            set_state(State::Failed, "Could not start tcpdump monitor.");
            return;
        }
        refresh_timer_ = lv_timer_create(refresh_timer_cb, 1000, this);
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

void WifiGuardianScreen::consume_lines() {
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
        if (!packet.valid || (!packet.deauth && !packet.disassoc)) {
            continue;
        }
        const std::string source = packet.sa.empty() ? packet.bssid : packet.sa;
        const std::string bssid = packet.bssid;
        if (source.empty()) {
            continue;
        }
        if (packet.deauth) {
            ++total_deauth_;
        }
        if (packet.disassoc) {
            ++total_disassoc_;
        }
        auto it = std::find_if(alerts_.begin(), alerts_.end(), [&](const AlertSource& a) {
            return a.source == source && a.bssid == bssid;
        });
        if (it == alerts_.end()) {
            if (alerts_.size() < 256) {
                AlertSource alert;
                alert.source = source;
                alert.bssid = bssid;
                alert.rssi = packet.rssi;
                alerts_.push_back(alert);
                it = alerts_.end() - 1;
            }
            else {
                continue;
            }
        }
        if (packet.deauth) {
            ++it->deauth;
        }
        if (packet.disassoc) {
            ++it->disassoc;
        }
        it->rssi = packet.rssi;
    }
    if (pos > 0) {
        pending_line_.erase(0, pos);
    }
}

void WifiGuardianScreen::refresh_timer_cb(lv_timer_t* timer) {
    auto* self = static_cast<WifiGuardianScreen*>(lv_timer_get_user_data(timer));
    if (self) {
        self->refresh_list();
    }
}

void WifiGuardianScreen::refresh_list() {
    if (phase_ != Phase::Capture || !list_) {
        return;
    }
    // Per-second deauth/disassoc rate per source; >= 10 frames/s is a flood.
    for (auto& alert : alerts_) {
        const int32_t current = alert.deauth + alert.disassoc;
        const std::string key = alert.source + "->" + alert.bssid;
        const auto it = previous_totals_.find(key);
        alert.rate = it != previous_totals_.end() ? std::max(0, current - it->second) : 0;
        previous_totals_[key] = current;
        if (alert.rate >= 10) {
            alert.flood = true;
            if (flood_notified_.insert(key).second) {
                const std::string message = "Threat Matrix: deauth flood from " + alert.source + " to " +
                                            alert.bssid + " (" + std::to_string(alert.rate) + "/s)";
                std::thread([message] { platform::send_webhook(message); }).detach();
                if (toast_) {
                    toast_->show("Deauth flood " + alert.source + " " + std::to_string(alert.rate) + "/s",
                                 view::widgets::ToastTone::Warning,
                                 3000);
                }
            }
        }
    }
    std::ostringstream signature;
    signature << alerts_.size() << ":" << total_deauth_ << ":" << total_disassoc_;
    for (const auto& alert : alerts_) {
        signature << alert.source << "=" << alert.deauth << "/" << alert.disassoc << "/" << alert.flood
                  << ";";
    }
    if (signature.str() != signature_) {
        signature_ = signature.str();
        std::sort(alerts_.begin(), alerts_.end(), [](const AlertSource& a, const AlertSource& b) {
            return (a.deauth + a.disassoc) > (b.deauth + b.disassoc);
        });
        if (chart_) {
            std::vector<float> bars;
            for (std::size_t i = 0; i < alerts_.size() && i < 12; ++i) {
                bars.push_back(static_cast<float>(alerts_[i].deauth + alerts_[i].disassoc));
            }
            chart_->set_values(bars);
        }
        const int32_t previous = list_->selected();
        list_->clear();
        for (const auto& alert : alerts_) {
            std::ostringstream title;
            title << alert.source << " -> " << alert.bssid;
            std::ostringstream value;
            value << "deauth " << alert.deauth << " disassoc " << alert.disassoc << " " << alert.rssi
                  << "dBm";
            if (alert.flood) {
                value << " FLOOD " << alert.rate << "/s";
            }
            list_->add_row(
                title.str(), value.str(), true, alert.flood ? view::ICON_LIGHTNING : view::ICON_SHIELD);
        }
        if (alerts_.empty()) {
            list_->add_row("No deauth/disassoc frames yet", "");
        }
        list_->set_selected(previous);
        list_->focus_selected();
        save_csv();
    }
    if (status_label_) {
        std::ostringstream status;
        status << "Alerts " << alerts_.size() << "  deauth " << total_deauth_ << "  disassoc "
               << total_disassoc_;
        lv_label_set_text(status_label_, status.str().c_str());
    }
}

void WifiGuardianScreen::save_csv() {
    if (loot_path_.empty()) {
        return;
    }
    std::string csv = "source,bssid,deauth_frames,disassoc_frames,rssi_dbm,flood,rate_per_sec\n";
    for (const auto& alert : alerts_) {
        csv += csv_quote(alert.source) + "," + csv_quote(alert.bssid) + "," + std::to_string(alert.deauth) +
               "," + std::to_string(alert.disassoc) + "," + std::to_string(alert.rssi) + "," +
               (alert.flood ? "true" : "false") + "," + std::to_string(alert.rate) + "\n";
    }
    platform::write_loot_text(loot_path_, csv);
}

std::unique_ptr<ModuleScreen> create_wifi_guardian_screen(ModuleContext& context) {
    return std::make_unique<WifiGuardianScreen>(context);
}

} // namespace screen
