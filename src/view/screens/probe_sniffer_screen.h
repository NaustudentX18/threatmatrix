/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_screen.h"
#include "process_runner.h"

#include <memory>
#include <string>
#include <vector>

namespace view::widgets {
class BarChartWidget;
class FocusList;
}

namespace screen {

// Passive probe-request sniffer: starts monitor mode on the dedicated radio,
// streams probe requests through tshark (wlan.fc.type_subtype == 0x04) and
// groups requested SSIDs by source MAC into a live list. Results are saved as
// CSV in loot. Stopping removes the monitor VIF and restores managed mode.
class ProbeSnifferScreen : public ModuleScreen {
  public:
    explicit ProbeSnifferScreen(ModuleContext& context);
    ~ProbeSnifferScreen() override;

  protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

  private:
    struct Client {
        std::string mac;
        std::string ssid;
        int32_t rssi{0};
        int32_t count{0};
    };
    enum class Phase { Idle, Setup, Capture };
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    static void refresh_timer_cb(lv_timer_t* timer);
    void consume_lines(bool flush);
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
    std::vector<Client> clients_;
    std::unique_ptr<view::widgets::FocusList> list_;
    std::unique_ptr<view::widgets::BarChartWidget> chart_;
    lv_obj_t* status_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_probe_sniffer_screen(ModuleContext& context);

} // namespace screen
