/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"
#include "focus_list.h"
#include "settings.h"
#include "shell_context.h"

#include <functional>
#include <memory>

namespace view::widgets {
class Toast;
}

namespace screen {

// Brightness, screen timeout, colour mode and rotation, plus read-only
// device info. Every change goes through SettingsStore::update, so the shell
// applies it and a failed save is reported instead of being dropped.
class SettingsScreen : public BaseScreen {
public:
    explicit SettingsScreen(ShellContext& context);
    // Defined in the .cpp: the toast member needs the complete widget type.
    ~SettingsScreen() override;

protected:
    void build_content(lv_obj_t* content) override;
    void on_resume() override;

private:
    enum Row : int32_t {
        kRowColorMode = 0,
        kRowBrightness,
        kRowScreenTimeout,
        kRowRotation,
        kRowWifi,
        kRowEthernet,
        kRowBattery,
    };

    void adjust(int32_t index, int direction);
    void commit(const std::function<void(model::Settings&)>& mutate);
    void refresh();

    ShellContext& context_;
    std::unique_ptr<view::widgets::FocusList> list_;
    std::unique_ptr<view::widgets::Toast> toast_;
};

} // namespace screen
