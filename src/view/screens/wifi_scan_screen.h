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

// Structured Wi-Fi AP scan: runs `iw dev <radio> scan` as root, parses the
// SSID/BSSID/channel/signal/security fields into a selectable list, shows a
// detail view on Enter, and writes CSV + JSONL into the loot root.
class WifiScanScreen : public ModuleScreen {
public:
    explicit WifiScanScreen(ModuleContext& context);
    ~WifiScanScreen() override;

protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;
    bool handle_back() override;

private:
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    void populate();
    void show_detail(int32_t index);
    void save_results();

    platform::ProcessRunner runner_;
    std::string interface_;
    std::string output_;
    std::vector<model::ApInfo> aps_;
    std::vector<model::EvilTwinFinding> twins_;
    std::unique_ptr<view::widgets::FocusList> list_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* detail_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_wifi_scan_screen(ModuleContext& context);

} // namespace screen
