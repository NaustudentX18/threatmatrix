/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "host_scan_screen.h"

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

constexpr std::size_t kMaxLog = 64 * 1024;

std::string find_subnet() {
    std::vector<std::string> candidates;
    if (const std::string uplink = platform::default_route_interface(); !uplink.empty()) {
        candidates.push_back(uplink);
    }
    candidates.push_back("eth0");
    for (const auto& iface : platform::wireless_interfaces()) {
        candidates.push_back(iface);
    }
    for (const auto& iface : candidates) {
        const std::string cidr = platform::local_ipv4_cidr(iface);
        if (!cidr.empty()) {
            return cidr;
        }
    }
    return {};
}

} // namespace

HostScanScreen::HostScanScreen(ModuleContext& context) : ModuleScreen(context) {}

HostScanScreen::~HostScanScreen() {
    stop_module();
}

void HostScanScreen::start_module() {
    if (!platform::binary_exists("nmap")) {
        set_state(State::Unavailable, "`nmap` is not installed (package: nmap).");
        return;
    }
    subnet_ = find_subnet();
    if (subnet_.empty()) {
        set_state(State::Unavailable, "No IPv4 subnet on an active interface. Connect Wi-Fi/Ethernet first.");
        return;
    }
    output_.clear();
    phase_ = Phase::Discovering;
    set_state(State::Running, "");
    if (status_label_) {
        lv_label_set_text(status_label_, ("Discovering " + subnet_ + " ...").c_str());
    }
    if (!runner_.start({"nmap", "-sn", "-T4", "-n", subnet_}, &HostScanScreen::on_output_trampoline, this, {}, true)) {
        set_state(State::Failed, "Could not start nmap.");
    }
}

void HostScanScreen::stop_module() {
    runner_.stop();
}

void HostScanScreen::build_module(lv_obj_t* module_area) {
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
    list_->set_on_activate([this](int32_t index) { start_port_scan(index); });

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
    lv_obj_add_flag(log_box_, LV_OBJ_FLAG_HIDDEN);
}

bool HostScanScreen::handle_back() {
    if (phase_ == Phase::PortScan) {
        runner_.stop();
        phase_ = Phase::HostList;
        if (log_box_) {
            lv_obj_add_flag(log_box_, LV_OBJ_FLAG_HIDDEN);
        }
        if (list_) {
            lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
            list_->focus_selected();
        }
        if (status_label_) {
            const std::string status = std::to_string(hosts_.size()) + " hosts  " + subnet_;
            lv_label_set_text(status_label_, status.c_str());
        }
        return true;
    }
    return false;
}

void HostScanScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<HostScanScreen*>(owner)->on_output(text, exited);
}

void HostScanScreen::on_output(const std::string& text, bool exited) {
    if (phase_ == Phase::Discovering) {
        if (output_.size() < 512 * 1024) {
            output_ += text;
        }
        if (exited) {
            populate_hosts();
        }
        return;
    }
    if (phase_ == Phase::PortScan) {
        append_log(text);
        if (exited) {
            append_log("\n[scan finished]");
            if (!scan_target_.empty()) {
                const std::string path = platform::new_loot_path("network", "nmap_ports", ".txt");
                platform::write_loot_text(path, output_);
                if (status_label_) {
                    std::string status = "Port scan done " + scan_target_ + " (saved)";
                    lv_label_set_text(status_label_, status.c_str());
                }
            }
        }
    }
}

void HostScanScreen::populate_hosts() {
    hosts_ = model::parse_nmap_ping(output_);
    if (!list_) {
        return;
    }
    list_->clear();
    for (const auto& host : hosts_) {
        std::string value;
        if (!host.mac.empty()) {
            value = host.mac;
            if (!host.vendor.empty()) {
                value += " " + host.vendor;
            }
        }
        list_->add_row(host.ip, value, true, view::ICON_NET);
    }
    if (hosts_.empty()) {
        if (status_label_) {
            lv_label_set_text(status_label_, "No hosts found");
        }
        return;
    }
    list_->focus_selected();
    const std::string path = platform::new_loot_path("network", "nmap_discovery", ".txt");
    platform::write_loot_text(path, output_);
    phase_ = Phase::HostList;
    if (status_label_) {
        const std::string status = std::to_string(hosts_.size()) + " hosts " + subnet_ + " (saved)";
        lv_label_set_text(status_label_, status.c_str());
    }
}

void HostScanScreen::start_port_scan(int32_t index) {
    if (phase_ != Phase::HostList || index < 0 || static_cast<std::size_t>(index) >= hosts_.size()) {
        return;
    }
    const std::string target = hosts_[static_cast<std::size_t>(index)].ip;
    if (target.empty()) {
        return;
    }
    phase_ = Phase::PortScan;
    scan_target_ = target;
    output_.clear();
    if (list_) {
        lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    }
    if (log_box_) {
        lv_obj_remove_flag(log_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (log_label_) {
        lv_label_set_text(log_label_, "");
    }
    if (status_label_) {
        const std::string status = "Port scan " + target + " (ESC stop)";
        lv_label_set_text(status_label_, status.c_str());
    }
    append_log("nmap -Pn -sV -O --osscan-guess -T4 " + target + "\n");
    if (!runner_.start({"nmap", "-Pn", "-sV", "-O", "--osscan-guess", "-T4", "--stats-every", "2s", target},
                       &HostScanScreen::on_output_trampoline,
                       this,
                       {},
                       true)) {
        append_log("Could not start nmap.\n");
        phase_ = Phase::HostList;
    }
}

void HostScanScreen::append_log(const std::string& text) {
    if (!log_label_ || !log_box_) {
        return;
    }
    if (output_.size() < kMaxLog) {
        output_ += text;
    }
    std::string current = lv_label_get_text(log_label_);
    if (current.size() + text.size() > kMaxLog) {
        current.clear();
        lv_label_set_text(log_label_, "");
    }
    lv_obj_update_layout(log_box_);
    lv_label_ins_text(log_label_, LV_LABEL_POS_LAST, text.c_str());
    lv_obj_update_layout(log_box_);
    lv_obj_scroll_to_y(log_box_, lv_obj_get_scroll_y(log_box_) + lv_obj_get_scroll_bottom(log_box_), LV_ANIM_OFF);
}

std::unique_ptr<ModuleScreen> create_host_scan_screen(ModuleContext& context) {
    return std::make_unique<HostScanScreen>(context);
}

} // namespace screen
