/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "module_screen.h"
#include "process_runner.h"

#include <string>

namespace screen {

// Rogue open AP + captive HTTP portal on the dedicated radio (authorized-use
// confirmation required). Runs the packaged evil_portal.py helper as root:
// hostapd + dnsmasq + HTTP server on :80, captures submitted credentials into
// <loot>/portal/creds.csv (0600) and streams status/capture lines to the log.
class EvilPortalScreen : public ModuleScreen {
  public:
    explicit EvilPortalScreen(ModuleContext& context);
    ~EvilPortalScreen() override;

  protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

  private:
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    void append_log(const std::string& text);

    platform::ProcessRunner runner_;
    bool stopped_{false};
    std::string interface_;
    std::string loot_dir_;
    std::string output_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* log_box_{nullptr};
    lv_obj_t* log_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_evil_portal_screen(ModuleContext& context);

} // namespace screen
