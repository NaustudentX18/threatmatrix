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

namespace screen {

// On-device injection self-test: starts monitor mode on the dedicated radio,
// runs `aireplay-ng --test` for 12 seconds, and writes the persistent
// WifiInject capability marker only when the tool reports "Injection is
// working!". Active: requires the authorized-use confirmation.
class InjectionTestScreen : public ModuleScreen {
  public:
    explicit InjectionTestScreen(ModuleContext& context);
    ~InjectionTestScreen() override;

  protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

  private:
    enum class Phase { Idle, Setup, Test, Done };
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    void finish_test();

    platform::ProcessRunner runner_;
    Phase phase_{Phase::Idle};
    bool stopped_{false};
    std::string interface_;
    std::string monitor_iface_;
    std::string output_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* result_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_injection_test_screen(ModuleContext& context);

} // namespace screen
