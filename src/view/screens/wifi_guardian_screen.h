/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_screen.h"
#include "process_runner.h"

#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace view::widgets {
class BarChartWidget;
class FocusList;
class Toast;
} // namespace view::widgets

namespace screen {

// Jam detect / WiFi Guardian: monitors deauthentication and disassociation
// frames in monitor mode through tshark, groups alerts by source and target
// BSSID, and saves incident rows to CSV in loot. Passive: transmits nothing.
class WifiGuardianScreen : public ModuleScreen {
public:
    explicit WifiGuardianScreen(ModuleContext& context);
    ~WifiGuardianScreen() override;

protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

private:
    struct AlertSource {
        std::string source;
        std::string bssid;
        int32_t deauth{0};
        int32_t disassoc{0};
        int32_t rssi{0};
        int32_t rate{0};
        bool flood{false};
    };
    enum class Phase { Idle, Setup, Capture };
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    static void refresh_timer_cb(lv_timer_t* timer);
    void consume_lines();
    void refresh_list();
    void save_csv();

    platform::ProcessRunner runner_;
    platform::ProcessRunner hopper_;
    lv_timer_t* refresh_timer_{nullptr};
    Phase phase_{Phase::Idle};
    bool stopped_{false};
    std::string interface_;
    std::string monitor_iface_;
    std::string plan_summary_;
    std::string pending_line_;
    std::string loot_path_;
    std::string signature_;
    int32_t total_deauth_{0};
    int32_t total_disassoc_{0};
    std::vector<AlertSource> alerts_;
    std::map<std::string, int32_t> previous_totals_;
    std::set<std::string> flood_notified_;
    std::unique_ptr<view::widgets::FocusList> list_;
    std::unique_ptr<view::widgets::BarChartWidget> chart_;
    std::unique_ptr<view::widgets::Toast> toast_;
    lv_obj_t* status_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_wifi_guardian_screen(ModuleContext& context);

} // namespace screen
