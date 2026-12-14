/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings_screen.h"

#include "asset_manager.h"
#include "device_status.h"
#include "settings_store.h"
#include "toast.h"

#include <algorithm>
#include <string>

namespace screen {
namespace {

constexpr int32_t kBrightnessStepPercent = 10;

std::string timeout_label(int32_t seconds) {
    if (seconds <= 0) {
        return "Never";
    }
    if (seconds < 60) {
        return std::to_string(seconds) + " s";
    }
    return std::to_string(seconds / 60) + " min";
}

std::string wifi_label(const platform::DeviceStatus& status) {
    if (!status.wifi_present) {
        return "Not present";
    }
    if (!status.wifi_connected) {
        return "Not connected";
    }
    if (status.wifi_strength_percent < 0) {
        return "Connected";
    }
    return "Connected " + std::to_string(status.wifi_strength_percent) + "%";
}

std::string ethernet_label(const platform::DeviceStatus& status) {
    if (!status.ethernet_present) {
        return "Not present";
    }
    return status.ethernet_connected ? "Connected" : "Not connected";
}

std::string battery_label(const platform::DeviceStatus& status) {
    if (!status.battery_present) {
        return "Not present";
    }
    const std::string charge =
        status.battery_percent >= 0 ? std::to_string(status.battery_percent) + "%" : "Unknown";
    return status.battery_charging ? "Charging " + charge : charge;
}

} // namespace

SettingsScreen::SettingsScreen(ShellContext& context)
    : BaseScreen(context.view_model, context.assets), context_(context) {
    init();
}

SettingsScreen::~SettingsScreen() = default;

void SettingsScreen::build_content(lv_obj_t* content) {
    set_title("Settings");
    set_nav_hints({
        {"F/X", "Move"},
        {"Z/C", "Adjust"},
        {"ENTER", "Next"},
        {"ESC", "Back"},
    });

    list_ = std::make_unique<view::widgets::FocusList>(content, view_model(), assets(), group());
    list_->build();
    list_->add_row("Colour mode");
    list_->add_row("Brightness");
    list_->add_row("Screen timeout");
    list_->add_row("Rotation");
    // Device info is read-only (adjust() ignores these rows) but must stay
    // focusable: the list only scrolls when a row takes focus, so a disabled
    // row below the fold could never be brought into view on the panel.
    list_->add_row("Wi-Fi");
    list_->add_row("Ethernet");
    list_->add_row("Battery");

    list_->set_on_adjust([this](int32_t index, int direction) { adjust(index, direction); });
    list_->set_on_activate([this](int32_t index) { adjust(index, 1); });

    toast_ = std::make_unique<view::widgets::Toast>(root(), view_model(), assets());
    toast_->build();

    refresh();
    list_->focus_selected();
}

void SettingsScreen::on_resume() {
    refresh();
    if (list_) {
        list_->focus_selected();
    }
}

void SettingsScreen::adjust(int32_t index, int direction) {
    switch (index) {
    case kRowColorMode:
        commit([](model::Settings& next) {
            next.color_mode = next.color_mode == model::ColorMode::Dark ? model::ColorMode::Light
                                                                       : model::ColorMode::Dark;
        });
        break;
    case kRowBrightness:
        commit([direction](model::Settings& next) {
            next.brightness_percent = std::clamp(next.brightness_percent + direction * kBrightnessStepPercent,
                                                 model::kBrightnessMinPercent,
                                                 model::kBrightnessMaxPercent);
        });
        break;
    case kRowScreenTimeout:
        commit([direction](model::Settings& next) {
            next.screen_timeout_seconds = model::cycle_supported_value(
                model::supported_screen_timeouts(), next.screen_timeout_seconds, direction);
        });
        break;
    case kRowRotation:
        commit([direction](model::Settings& next) {
            next.rotation_degrees =
                model::cycle_supported_value(model::supported_rotations(), next.rotation_degrees, direction);
        });
        break;
    default:
        // Device info rows are read-only.
        break;
    }
}

void SettingsScreen::commit(const std::function<void(model::Settings&)>& mutate) {
    std::string error;
    if (!context_.settings.update(mutate, error) && toast_) {
        toast_->show("Not saved: " + error, view::widgets::ToastTone::Error, 3600);
    }
    refresh();
}

void SettingsScreen::refresh() {
    if (!list_) {
        return;
    }

    const auto& settings = context_.settings.settings();
    list_->set_row_value(kRowColorMode, settings.dark_mode() ? "Dark" : "Light");
    list_->set_row_value(kRowBrightness, std::to_string(settings.brightness_percent) + "%");
    list_->set_row_value(kRowScreenTimeout, timeout_label(settings.screen_timeout_seconds));
    list_->set_row_value(kRowRotation, std::to_string(settings.rotation_degrees) + " deg");

    const auto status = platform::read_device_status();
    list_->set_row_value(kRowWifi, wifi_label(status));
    list_->set_row_value(kRowEthernet, ethernet_label(status));
    list_->set_row_value(kRowBattery, battery_label(status));
}

} // namespace screen
