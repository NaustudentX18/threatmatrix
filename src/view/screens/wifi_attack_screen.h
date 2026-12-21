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

// Active Wi-Fi actions on a selected AP, gated on verified injection and the
// per-session authorized-use confirmation (ModuleScreen active gate):
//   - Deauth flood (aireplay-ng --deauth 0 -a <bssid> <mon>)
//   - Beacon spam (mdk4 b -s 100 -n <ssid> <mon>)
//   - Auth flood  (mdk4 a -a <bssid> <mon>)
// Monitor mode is created only for the attack and torn down on stop/ESC.
class WifiAttackScreen : public ModuleScreen {
  public:
    explicit WifiAttackScreen(ModuleContext& context);
    ~WifiAttackScreen() override;

  protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;
    bool handle_back() override;

  private:
    enum class Phase { Idle, Scan, ApList, ActionList, Setup, Attack };
    enum class AttackPlan { Deauth, Beacon, AuthFlood };
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    void populate_aps();
    void show_actions(std::size_t ap_index);
    void show_ap_list();
    void start_attack(AttackPlan plan);
    void append_log(const std::string& text);
    void stop_attack(bool resume_actions);

    platform::ProcessRunner runner_;
    Phase phase_{Phase::Idle};
    bool stopped_{false};
    std::string interface_;
    std::string monitor_iface_;
    std::string output_;
    std::string scan_output_;
    std::string log_output_;
    std::vector<model::ApInfo> aps_;
    std::size_t selected_ap_{0};
    AttackPlan plan_{AttackPlan::Deauth};
    std::unique_ptr<view::widgets::FocusList> list_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* log_box_{nullptr};
    lv_obj_t* log_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_wifi_attack_screen(ModuleContext& context);

} // namespace screen
