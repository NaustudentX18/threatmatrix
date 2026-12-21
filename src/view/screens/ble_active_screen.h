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
#include <vector>

namespace view::widgets {
class FocusList;
}

namespace screen {

// Active BLE advertising suite: beacon, spam, replay/spoof, tracker advert.
// Requires the authorized-use confirmation (descriptor.active = true).
class BleActiveScreen : public ModuleScreen {
public:
    struct Mode {
        const char* title;
        const char* mode;
        const char* hex;
    };

    explicit BleActiveScreen(ModuleContext& context);
    ~BleActiveScreen() override;

protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;
    bool handle_back() override;

private:
    void on_output(const std::string& text, bool exited);
    static void on_output_trampoline(void* owner, const std::string& text, bool exited);
    void start_mode(int32_t index);

    platform::ProcessRunner runner_;
    std::string output_;
    std::unique_ptr<view::widgets::FocusList> list_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* log_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_ble_active_screen(ModuleContext& context);

} // namespace screen
