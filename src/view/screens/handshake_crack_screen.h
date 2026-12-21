/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_screen.h"
#include "process_runner.h"
#include "wifi_scan.h"

#include <memory>
#include <string>
#include <vector>

namespace view::widgets {
class FocusList;
}

namespace screen {

// WPA handshake capture and cracking, gated on verified injection and the
// per-session authorized-use confirmation:
//   - airodump-ng -c <ch> --bss <bssid> -w <loot prefix> <mon>   (capture)
//   - deauth kick while capture is running (aireplay-ng --deauth 5)
//   - aircrack-ng -w <wordlist> <loot cap>                       (crack)
// On success the recovered PSK is written to loot.
class HandshakeCrackScreen : public ModuleScreen {
  public:
    explicit HandshakeCrackScreen(ModuleContext& context);
    ~HandshakeCrackScreen() override;

  protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

  private:
    enum class Phase { Idle, Scan, ApList, Capture, Kick, Crack, Done };
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    void populate_aps();
    void show_aps();
    void start_capture(std::size_t ap_index);
    void start_kick();
    void finish_capture();
    void clear_timers();
    void start_crack();
    void append_log(const std::string& text);

    static void kick_output_trampoline(void* owner, const std::string& text, bool exited);
    static void kick_timer_cb(lv_timer_t* timer);
    static void capture_timer_cb(lv_timer_t* timer);

    platform::ProcessRunner runner_;
    platform::ProcessRunner kick_runner_;
    lv_timer_t* kick_timer_{nullptr};
    lv_timer_t* capture_timer_{nullptr};
    bool capture_finishing_{false};
    Phase phase_{Phase::Idle};
    bool stopped_{false};
    std::string interface_;
    std::string monitor_iface_;
    std::string scan_output_;
    std::string output_;
    std::string cap_prefix_;
    std::string target_bssid_;
    int32_t target_channel_{0};
    std::vector<model::ApInfo> aps_;
    std::size_t selected_ap_{0};
    std::unique_ptr<view::widgets::FocusList> list_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* result_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_handshake_crack_screen(ModuleContext& context);

} // namespace screen
