/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "gps_parse.h"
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

// Wi-Fi survey / wardriving: scans APs on the wireless radio, queries local
// gpsd for a fix (2s), and writes a CSV of APs tagged with lat/lon/alt (or
// 0,0 + gps_fixed=false when no fix is available) into loot.
class WardriveScreen : public ModuleScreen {
  public:
    explicit WardriveScreen(ModuleContext& context);
    ~WardriveScreen() override;

  protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

  private:
    enum class Phase { Idle, Scan, Gps, Done };
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    void start_gps();
    void finish();

    platform::ProcessRunner runner_;
    Phase phase_{Phase::Idle};
    std::string interface_;
    std::string scan_output_;
    std::string gps_output_;
    std::vector<model::ApInfo> aps_;
    model::GpsFix fix_;
    std::string saved_path_;
    std::unique_ptr<view::widgets::FocusList> list_;
    lv_obj_t* status_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_wardrive_screen(ModuleContext& context);

} // namespace screen
