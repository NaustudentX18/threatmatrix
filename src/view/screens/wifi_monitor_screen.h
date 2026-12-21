/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "airodump_parser.h"
#include "module_screen.h"
#include "process_runner.h"

#include <memory>
#include <string>

namespace view::widgets {
class BarChartWidget;
class FocusList;
}

namespace screen {

// Monitor-mode workspace: brings the dedicated radio (wlan1/ALSA, never the
// uplink) up in monitor mode, runs airodump-ng as root with CSV output into
// the loot directory, and shows live AP + client tables parsed from the CSV.
// The capture (.cap + CSV) stays in loot on stop; the monitor VIF is removed.
class WifiMonitorScreen : public ModuleScreen {
  public:
    explicit WifiMonitorScreen(ModuleContext& context);
    ~WifiMonitorScreen() override;

  protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

  private:
    enum class Phase { Idle, Setup, Capture };
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    static void refresh_timer_cb(lv_timer_t* timer);
    void start_capture();
    void refresh_snapshot();
    void cleanup_monitor();

    platform::ProcessRunner runner_;
    lv_timer_t* refresh_timer_{nullptr};
    Phase phase_{Phase::Idle};
    bool stopped_{false};
    std::string interface_;
    std::string monitor_iface_;
    std::string plan_summary_;
    std::string prefix_;
    std::string setup_output_;
    std::string capture_output_;
    std::string last_signature_;
    model::AirodumpSnapshot snapshot_;
    std::unique_ptr<view::widgets::FocusList> list_;
    std::unique_ptr<view::widgets::BarChartWidget> chart_;
    lv_obj_t* status_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_wifi_monitor_screen(ModuleContext& context);

} // namespace screen
