/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "focus_list.h"
#include "module_screen.h"
#include "process_runner.h"
#include "wps_attack.h"

#include <memory>
#include <string>
#include <vector>

namespace view::widgets {
class FocusList;
}

namespace screen {

// WPS PIN attack (reaver) against a WPS-capable AP picked from the live scan.
// Active: requires verified injection and the authorized-use confirmation.
// On success the recovered PIN/PSK is written to loot.
class WpsAttackScreen : public ModuleScreen {
  public:
    explicit WpsAttackScreen(ModuleContext& context);
    ~WpsAttackScreen() override;

  protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

  private:
    enum class Phase { Scan, TargetList, Attack, Done };
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    void populate_targets();
    void show_targets();
    void start_reaver(const model::WpsTarget& target);

    platform::ProcessRunner runner_;
    Phase phase_{Phase::Scan};
    bool stopped_{false};
    std::string interface_;
    std::string monitor_iface_;
    std::string scan_output_;
    std::vector<model::WpsTarget> targets_;
    std::string output_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* result_label_{nullptr};
    view::widgets::FocusList* list_{nullptr};
};

std::unique_ptr<ModuleScreen> create_wps_attack_screen(ModuleContext& context);

} // namespace screen
