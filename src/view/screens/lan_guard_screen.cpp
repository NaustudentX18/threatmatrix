/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "lan_guard_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "focus_list.h"
#include "loot.h"
#include "scheduler.h"
#include "theme.h"
#include "toast.h"
#include "ui_const.h"

#include <fstream>
#include <sstream>
#include <thread>

namespace screen {

LanGuardScreen::LanGuardScreen(ModuleContext& context) : ModuleScreen(context) {
}

LanGuardScreen::~LanGuardScreen() {
    stop_module();
}

void LanGuardScreen::start_module() {
    alerts_.clear();
    baseline_.clear();
    seen_alerts_.clear();
    baseline_ready_ = false;
    loot_path_ = platform::new_loot_path("network", "lan_guard_alerts", ".csv");
    set_state(State::Running, "");
    if (!timer_) {
        timer_ = lv_timer_create(&LanGuardScreen::poll_timer_cb, 2000, this);
    }
    poll();
}

void LanGuardScreen::stop_module() {
    if (timer_) {
        lv_timer_delete(timer_);
        timer_ = nullptr;
    }
    if (!alerts_.empty()) {
        save_csv();
    }
}

void LanGuardScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_obj_set_height(status_label_, 14);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_label_set_text(status_label_, "Building ARP baseline ...");

    list_ = std::make_unique<view::widgets::FocusList>(module_area, view_model(), assets(), group());
    list_->build();
    lv_obj_set_height(list_->root(), 116);
    lv_obj_align(list_->root(), LV_ALIGN_TOP_MID, 0, 16);

    toast_ = std::make_unique<view::widgets::Toast>(root(), view_model(), assets());
    toast_->build();
}

void LanGuardScreen::poll_timer_cb(lv_timer_t* timer) {
    auto* self = static_cast<LanGuardScreen*>(lv_timer_get_user_data(timer));
    if (self) {
        self->poll();
    }
}

std::map<std::string, std::string> LanGuardScreen::read_arp() {
    std::map<std::string, std::string> table;
    std::ifstream file("/proc/net/arp");
    std::string line;
    std::getline(file, line); // header
    while (std::getline(file, line)) {
        std::istringstream stream(line);
        std::string ip, hw_type, flags, mac, mask, device;
        if (!(stream >> ip >> hw_type >> flags >> mac >> mask >> device)) {
            continue;
        }
        if (flags == "0x0" || mac == "00:00:00:00:00:00") {
            continue;
        }
        table[ip] = mac;
    }
    return table;
}

void LanGuardScreen::poll() {
    if (!list_) {
        return;
    }
    const auto current = read_arp();
    if (!baseline_ready_) {
        baseline_ = current;
        baseline_ready_ = true;
        list_->clear();
        if (baseline_.empty()) {
            list_->add_row("No ARP entries yet", "baseline armed");
        }
        else {
            for (const auto& [ip, mac] : baseline_) {
                list_->add_row(ip, mac + " baseline", true, view::ICON_SHIELD);
            }
        }
        if (status_label_) {
            const std::string status = "Baseline " + std::to_string(baseline_.size()) + " devices monitored";
            lv_label_set_text(status_label_, status.c_str());
        }
        return;
    }
    for (const auto& [ip, mac] : current) {
        const auto base = baseline_.find(ip);
        if (base == baseline_.end()) {
            const std::string key = "NEW:" + ip + ":" + mac;
            if (seen_alerts_.insert(key).second) {
                alerts_.push_back(Alert{ip, mac, "NEW"});
                baseline_[ip] = mac;
                if (toast_) {
                    toast_->show("LAN NEW " + ip + " " + mac, view::widgets::ToastTone::Warning, 3000);
                }
                const std::string message = "Threat Matrix LAN guard: NEW device " + ip + " (" + mac + ")";
                std::thread([message] { platform::send_webhook(message); }).detach();
            }
        }
        else if (base->second != mac) {
            const std::string key = "CHANGE:" + ip + ":" + base->second + "->" + mac;
            if (seen_alerts_.insert(key).second) {
                alerts_.push_back(Alert{ip, mac + " (was " + base->second + ")", "MAC CHANGE"});
                base->second = mac;
                if (toast_) {
                    toast_->show("LAN MAC CHANGE " + ip, view::widgets::ToastTone::Error, 3000);
                }
                const std::string message = "Threat Matrix LAN guard: MAC change " + ip + " -> " + mac;
                std::thread([message] { platform::send_webhook(message); }).detach();
            }
        }
    }
    if (!alerts_.empty()) {
        list_->clear();
        for (const auto& alert : alerts_) {
            list_->add_row(alert.kind + " " + alert.ip, alert.mac, true, view::ICON_LIGHTNING);
        }
        save_csv();
    }
    if (status_label_) {
        const std::string status = "Monitoring " + std::to_string(current.size()) + " ARP entries, " +
                                   std::to_string(alerts_.size()) + " alerts";
        lv_label_set_text(status_label_, status.c_str());
    }
}

void LanGuardScreen::save_csv() {
    if (loot_path_.empty()) {
        return;
    }
    std::string csv = "kind,ip,mac\n";
    for (const auto& alert : alerts_) {
        csv += "\"" + alert.kind + "\",\"" + alert.ip + "\",\"" + alert.mac + "\"\n";
    }
    platform::write_loot_text(loot_path_, csv);
}

std::unique_ptr<ModuleScreen> create_lan_guard_screen(ModuleContext& context) {
    return std::make_unique<LanGuardScreen>(context);
}

} // namespace screen
