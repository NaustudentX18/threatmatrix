/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_screen.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace view::widgets {
class FocusList;
class Toast;
} // namespace view::widgets

namespace screen {

// LAN guard: snapshots the ARP table as a baseline, then alerts on new
// devices or MAC changes, with toast + webhook and CSV loot logging.
class LanGuardScreen : public ModuleScreen {
public:
    explicit LanGuardScreen(ModuleContext& context);
    ~LanGuardScreen() override;

protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

private:
    struct Alert {
        std::string ip;
        std::string mac;
        std::string kind;
    };
    void poll();
    static void poll_timer_cb(lv_timer_t* timer);
    static std::map<std::string, std::string> read_arp();
    void save_csv();

    lv_timer_t* timer_{nullptr};
    lv_obj_t* status_label_{nullptr};
    std::unique_ptr<view::widgets::FocusList> list_;
    std::unique_ptr<view::widgets::Toast> toast_;
    std::map<std::string, std::string> baseline_;
    std::set<std::string> seen_alerts_;
    std::vector<Alert> alerts_;
    std::string loot_path_;
    bool baseline_ready_{false};
};

std::unique_ptr<ModuleScreen> create_lan_guard_screen(ModuleContext& context);

} // namespace screen
