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

// BLE GATT client: scans for a target, then enumerates services,
// characteristics, and descriptors over BlueZ D-Bus and reads readable values.
class BleGattScreen : public ModuleScreen {
public:
    explicit BleGattScreen(ModuleContext& context);
    ~BleGattScreen() override;

protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;
    bool handle_back() override;

private:
    enum class Phase { Scan, Result };
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    void populate();
    void run_gatt(int32_t index);
    void show_result(const std::string& text);

    platform::ProcessRunner runner_;
    std::string output_;
    std::string gatt_output_;
    std::vector<model::BleDevice> devices_;
    std::unique_ptr<view::widgets::FocusList> list_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* detail_label_{nullptr};
    Phase phase_{Phase::Scan};
};

std::unique_ptr<ModuleScreen> create_ble_gatt_screen(ModuleContext& context);

} // namespace screen
