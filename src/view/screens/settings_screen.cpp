/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings_screen.h"

#include "asset_manager.h"
#include "i18n.h"
#include "bindings.h"
#include "device_status.h"
#include "sha256.h"
#include "settings_store.h"
#include "theme.h"
#include "toast.h"
#include "ui_const.h"

#include <algorithm>
#include <string>

namespace screen {
namespace {

constexpr int32_t kBrightnessStepPercent = 10;

view::AccentTheme to_view_theme(model::AccentThemeId id) {
    return static_cast<view::AccentTheme>(static_cast<uint8_t>(id));
}

model::AccentThemeId to_model_theme(view::AccentTheme id) {
    return static_cast<model::AccentThemeId>(static_cast<uint8_t>(id));
}

std::string timeout_label(int32_t seconds) {
    if (seconds <= 0) {
        return app::i18n::tr("Never");
    }
    if (seconds < 60) {
        return std::to_string(seconds) + " s";
    }
    return std::to_string(seconds / 60) + " min";
}

std::string wifi_label(const platform::DeviceStatus& status) {
    if (!status.wifi_present) {
        return app::i18n::tr("Not present");
    }
    if (!status.wifi_connected) {
        return app::i18n::tr("Not connected");
    }
    if (status.wifi_strength_percent < 0) {
        return app::i18n::tr("Connected");
    }
    return app::i18n::tr("Connected") + " " + std::to_string(status.wifi_strength_percent) + "%";
}

std::string ethernet_label(const platform::DeviceStatus& status) {
    if (!status.ethernet_present) {
        return app::i18n::tr("Not present");
    }
    return status.ethernet_connected ? app::i18n::tr("Connected") : app::i18n::tr("Not connected");
}

std::string battery_label(const platform::DeviceStatus& status) {
    if (!status.battery_present) {
        return app::i18n::tr("Not present");
    }
    const std::string charge =
        status.battery_percent >= 0 ? std::to_string(status.battery_percent) + "%" : app::i18n::tr("Unknown");
    return status.battery_charging ? app::i18n::tr("Charging") + " " + charge : charge;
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
    list_->add_header(app::i18n::tr("APPEARANCE"));
    list_->add_row(app::i18n::tr("Colour mode"), "", true, view::ICON_MOON);
    list_->add_row(app::i18n::tr("Accent theme"), "", true, view::ICON_WAVE);
    list_->add_row(app::i18n::tr("Brightness"), "", true, view::ICON_SUN);
    list_->add_row(app::i18n::tr("Screen timeout"), "", true, view::ICON_ARROW_CLOCKWISE);
    list_->add_row(app::i18n::tr("Rotation"), "", true, view::ICON_ARROW_CLOCKWISE);
    list_->add_row(app::i18n::tr("Language"), "", true, view::ICON_GLOBE);
    list_->add_header(app::i18n::tr("SECURITY"));
    list_->add_row(app::i18n::tr("PIN lock"), "", true, view::ICON_LOCK);
    list_->add_header(app::i18n::tr("DATA"));
    list_->add_row(app::i18n::tr("Loot export"), "", true, view::ICON_DOWNLOAD);
    // Device info is read-only (adjust() ignores these rows) but must stay
    // focusable: the list only scrolls when a row takes focus, so a disabled
    // row below the fold could never be brought into view on the panel.
    list_->add_header(app::i18n::tr("DEVICE"));
    list_->add_row(app::i18n::tr("Wi-Fi"), "", true, view::ICON_WIFI_HIGH);
    list_->add_row(app::i18n::tr("Ethernet"), "", true, view::ICON_ETHERNET);
    list_->add_row(app::i18n::tr("Battery"), "", true, view::ICON_BAT_FULL);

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
            next.color_mode =
                next.color_mode == model::ColorMode::Dark ? model::ColorMode::Light : model::ColorMode::Dark;
        });
        break;
    case kRowAccentTheme:
        commit([direction](model::Settings& next) {
            next.accent_theme =
                to_model_theme(view::cycle_accent_theme(to_view_theme(next.accent_theme), direction));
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
    case kRowLanguage:
        commit([direction](model::Settings& next) {
            next.language = app::i18n::cycle_language(next.language, direction);
        });
        break;
    case kRowPin:
        open_pin_prompt(!context_.settings.settings().pin_enabled);
        break;
    case kRowLootExport:
        open_export_prompt();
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
    list_->set_row_value(kRowColorMode, app::i18n::tr(settings.dark_mode() ? "Dark" : "Light"));
    list_->set_row_value(kRowAccentTheme, view::accent_theme_label(to_view_theme(settings.accent_theme)));
    list_->set_row_value(kRowBrightness, std::to_string(settings.brightness_percent) + "%");
    list_->set_row_value(kRowScreenTimeout, timeout_label(settings.screen_timeout_seconds));
    list_->set_row_value(kRowRotation, std::to_string(settings.rotation_degrees) + " deg");
    list_->set_row_value(kRowLanguage, app::i18n::language_label(settings.language));
    list_->set_row_value(kRowPin, app::i18n::tr(settings.pin_enabled ? "On" : "Off"));
    list_->set_row_value(kRowLootExport,
                         settings.export_dest.empty() ? app::i18n::tr("Not set") : settings.export_dest);

    const auto status = platform::read_device_status();
    list_->set_row_value(kRowWifi, wifi_label(status));
    list_->set_row_value(kRowEthernet, ethernet_label(status));
    list_->set_row_value(kRowBattery, battery_label(status));
}

void SettingsScreen::open_pin_prompt(bool disabling) {
    prompt_disabling_ = disabling;
    ensure_prompt_box();
    lv_textarea_set_password_mode(prompt_input_, true);
    lv_textarea_set_max_length(prompt_input_, 4);
    lv_textarea_set_accepted_chars(prompt_input_, "0123456789");
    lv_label_set_text(prompt_label_,
                      prompt_disabling_ ? "Enter current PIN to disable lock" : "Set a 4-digit PIN");
    lv_label_set_text(prompt_hint_, "ENTER confirm  ESC cancel");
    lv_textarea_set_text(prompt_input_, "");
    open_prompt();
}

void SettingsScreen::ensure_prompt_box() {
    if (prompt_box_) {
        return;
    }
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;
    prompt_box_ = lv_obj_create(content());
    lv_obj_remove_style_all(prompt_box_);
    lv_obj_set_size(prompt_box_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_pad_all(prompt_box_, 8, 0);
    lv_obj_set_style_bg_opa(prompt_box_, LV_OPA_COVER, 0);
    reactive::bind_theme(prompt_box_, view_model().dark_mode_subject(), reactive::ThemeRole::Surface);

    prompt_label_ = lv_label_create(prompt_box_);
    lv_obj_set_pos(prompt_label_, 4, 6);
    lv_obj_set_width(prompt_label_, 300);
    lv_obj_set_style_text_font(prompt_label_, face, 0);
    reactive::bind_theme(prompt_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    prompt_input_ = lv_textarea_create(prompt_box_);
    lv_obj_set_width(prompt_input_, 140);
    lv_obj_set_height(prompt_input_, 28);
    lv_obj_set_pos(prompt_input_, 4, 28);
    lv_textarea_set_one_line(prompt_input_, true);
    lv_obj_add_event_cb(prompt_input_, pin_ready_cb, LV_EVENT_READY, this);

    prompt_hint_ = lv_label_create(prompt_box_);
    lv_obj_set_pos(prompt_hint_, 4, 64);
    lv_obj_set_style_text_font(prompt_hint_, face, 0);
    reactive::bind_theme(prompt_hint_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
}

void SettingsScreen::open_prompt() {
    lv_obj_remove_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
    if (list_) {
        lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    }
    lv_group_focus_obj(prompt_input_);
}

void SettingsScreen::close_pin_prompt() {
    if (prompt_box_) {
        lv_obj_add_flag(prompt_box_, LV_OBJ_FLAG_HIDDEN);
    }
    if (list_) {
        lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
        list_->focus_selected();
    }
}

void SettingsScreen::pin_ready_cb(lv_event_t* event) {
    auto* self = static_cast<SettingsScreen*>(lv_event_get_user_data(event));
    if (!self) {
        return;
    }
    // One input, two prompts: pick the submit handler by password mode.
    if (lv_textarea_get_password_mode(self->prompt_input_)) {
        self->submit_pin();
    }
    else {
        self->submit_export_dest();
    }
}

void SettingsScreen::open_export_prompt() {
    prompt_disabling_ = false;
    ensure_prompt_box();
    lv_textarea_set_password_mode(prompt_input_, false);
    lv_textarea_set_max_length(prompt_input_, 120);
    lv_textarea_set_accepted_chars(prompt_input_, nullptr);
    lv_label_set_text(prompt_label_, "Loot export destination:");
    lv_label_set_text(prompt_hint_, "Absolute path (e.g. /mnt/pc-share)\nENTER confirm  ESC cancel");
    lv_textarea_set_text(prompt_input_, context_.settings.settings().export_dest.c_str());
    open_prompt();
}

void SettingsScreen::close_export_prompt() {
    close_pin_prompt();
}

void SettingsScreen::submit_export_dest() {
    if (!prompt_input_) {
        return;
    }
    const std::string dest = lv_textarea_get_text(prompt_input_);
    if (dest.empty()) {
        if (toast_) {
            toast_->show("Export destination is empty", view::widgets::ToastTone::Warning, 2400);
        }
        return;
    }
    commit([dest](model::Settings& next) { next.export_dest = dest; });
    close_export_prompt();
}

void SettingsScreen::submit_pin() {
    if (!prompt_input_) {
        return;
    }
    const std::string pin = lv_textarea_get_text(prompt_input_);
    if (pin.size() != 4) {
        if (toast_) {
            toast_->show("PIN must be 4 digits", view::widgets::ToastTone::Warning, 2400);
        }
        return;
    }
    if (prompt_disabling_) {
        const auto& current = context_.settings.settings();
        if (model::sha256_hex(current.pin_salt + ":" + pin) != current.pin_hash) {
            if (toast_) {
                toast_->show("Wrong PIN", view::widgets::ToastTone::Error, 2400);
            }
            lv_textarea_set_text(prompt_input_, "");
            return;
        }
        commit([](model::Settings& next) {
            next.pin_enabled = false;
            next.pin_salt.clear();
            next.pin_hash.clear();
        });
    }
    else {
        const std::string salt = std::to_string(lv_tick_get()) + "-" + std::to_string(std::rand());
        const std::string hash = model::sha256_hex(salt + ":" + pin);
        commit([salt, hash](model::Settings& next) {
            next.pin_enabled = true;
            next.pin_salt = salt;
            next.pin_hash = hash;
        });
    }
    close_pin_prompt();
}

} // namespace screen
