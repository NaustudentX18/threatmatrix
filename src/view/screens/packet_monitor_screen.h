/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_screen.h"
#include "process_runner.h"

#include <cstdint>
#include <map>
#include <memory>
#include <string>

namespace view::widgets {
class BarChartWidget;
}

namespace screen {

// Live passive frame counters from monitor mode: total frames/bytes, split by
// 802.11 frame type (management/control/data) and per channel (radiotap).
// Works on the dedicated radio via tshark field output; no UI work per packet.
class PacketMonitorScreen : public ModuleScreen {
  public:
    explicit PacketMonitorScreen(ModuleContext& context);
    ~PacketMonitorScreen() override;

  protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

  private:
    enum class Phase { Idle, Setup, Capture };
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    static void refresh_timer_cb(lv_timer_t* timer);
    void consume_lines();
    void refresh_text();
    void save_summary();

    platform::ProcessRunner runner_;
    platform::ProcessRunner hopper_;
    lv_timer_t* refresh_timer_{nullptr};
    Phase phase_{Phase::Idle};
    bool stopped_{false};
    std::string interface_;
    std::string monitor_iface_;
    std::string plan_summary_;
    std::string pending_line_;
    uint64_t total_frames_{0};
    uint64_t total_bytes_{0};
    uint64_t mgmt_frames_{0};
    uint64_t ctrl_frames_{0};
    uint64_t data_frames_{0};
    std::map<int32_t, uint64_t> channel_frames_;
    lv_obj_t* text_label_{nullptr};
    lv_obj_t* summary_label_{nullptr};
    lv_obj_t* status_label_{nullptr};
    std::unique_ptr<view::widgets::BarChartWidget> chart_;
};

std::unique_ptr<ModuleScreen> create_packet_monitor_screen(ModuleContext& context);

} // namespace screen
