/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "focus_list.h"
#include "module_screen.h"

#include <memory>

namespace screen {

// Hardware self-check: probes every platform::Capability and shows the label,
// available/missing state and the observed detail. Enter re-probes.
class RadioTestScreen : public ModuleScreen {
public:
    explicit RadioTestScreen(ModuleContext& context);
    ~RadioTestScreen() override = default;

protected:
    void start_module() override;
    void build_module(lv_obj_t* module_area) override;

private:
    void refresh();

    std::unique_ptr<view::widgets::FocusList> list_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* detail_label_{nullptr};
};

std::unique_ptr<ModuleScreen> create_radio_test_screen(ModuleContext& context);

} // namespace screen
