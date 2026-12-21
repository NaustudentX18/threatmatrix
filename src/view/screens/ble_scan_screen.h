/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "ble_scan.h"
#include "module_screen.h"
#include "process_runner.h"

#include <memory>
#include <string>
#include <vector>

namespace view::widgets {
class FocusList;
}

namespace screen {

// BLE discovery: powers the BlueZ adapter with btmgmt (root), runs a bounded
// btmgmt find scan, parses dev_found lines (address/type/RSSI/name) into a
// list with a detail view, and saves CSV + JSONL into loot.
class BleScanScreen : public ModuleScreen {
  public:
    explicit BleScanScreen(ModuleContext& context);
    ~BleScanScreen() override;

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

    platform::ProcessRunner runner_;
    std::string output_;
    std::vector<model::BleDevice> devices_;
    std::unique_ptr<view::widgets::FocusList> list_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* detail_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_ble_scan_screen(ModuleContext& context);

} // namespace screen
