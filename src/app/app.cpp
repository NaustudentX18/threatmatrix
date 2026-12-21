/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

#include "asset_manager.h"
#include "base_screen.h"
#include "backlight.h"
#include "base_viewmodel.h"
#include "framebuffer.h"
#include "help_popup.h"
#include "i18n.h"
#include "job_state.h"
#include "linux_input.h"
#include "logger.h"
#include "paths.h"
#include "scheduler.h"
#include "wifi_monitor.h"
#include "pin_lock_screen.h"
#include "screen_manager.h"
#include "screenshot_service.h"
#include "settings_store.h"
#include "theme.h"
#include "ui_const.h"
#include "toast.h"

#include <chrono>
#include <csignal>
#include <functional>
#include <string>
#include <thread>
#include <utility>

#if USE_DESKTOP
#include "desktop_simulator_frame.h"
#endif

#if !USE_DESKTOP
#if APP_USE_DRM
#include "src/drivers/display/drm/lv_linux_drm.h"
#else
#include "src/drivers/display/fb/lv_linux_fbdev.h"
#endif
#endif

#ifndef APP_FRAMEBUFFER_DEVICE
#define APP_FRAMEBUFFER_DEVICE "/dev/fb0"
#endif

#ifndef APP_DRM_DEVICE
#define APP_DRM_DEVICE "/dev/dri/card0"
#endif

#ifndef APP_DRM_CONNECTOR_ID
#define APP_DRM_CONNECTOR_ID -1
#endif

namespace app {
namespace {

volatile std::sig_atomic_t g_interrupted = 0;

void handle_interrupt(int) {
    g_interrupted = 1;
}

void quit_requested_observer(lv_observer_t* observer, lv_subject_t* subject) {
    auto* running = static_cast<bool*>(lv_observer_get_user_data(observer));
    if (running && lv_subject_get_int(subject)) {
        *running = false;
    }
}

// LVGL's built-in lv_delay_ms() busy-spins until the tick passes, which pegged
// the main thread at ~100% CPU even on an idle screen. Sleeping for real keeps
// the shell responsive while letting the CPU idle between frames/timers.
void os_delay(uint32_t ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// Blanks the panel after the configured idle time. Any key wakes it.
class IdleBlanker {
public:
    IdleBlanker() {
        overlay_ = lv_obj_create(lv_layer_top());
        lv_obj_remove_style_all(overlay_);
        lv_obj_set_size(overlay_, LV_PCT(100), LV_PCT(100));
        lv_obj_set_style_bg_color(overlay_, lv_color_black(), 0);
        lv_obj_set_style_bg_opa(overlay_, LV_OPA_COVER, 0);
        lv_obj_add_flag(overlay_, LV_OBJ_FLAG_HIDDEN);
    }

    void set_on_idle(std::function<void()> callback) {
        on_idle_ = std::move(callback);
    }

    void set_timeout_seconds(int32_t seconds) {
        timeout_ms_ = seconds > 0 ? static_cast<uint32_t>(seconds) * 1000U : 0U;
        note_activity();
    }

    void note_activity() {
        last_activity_ = lv_tick_get();
        idle_fired_ = false;
        if (overlay_ && !lv_obj_has_flag(overlay_, LV_OBJ_FLAG_HIDDEN)) {
            lv_obj_add_flag(overlay_, LV_OBJ_FLAG_HIDDEN);
        }
    }

    void update() {
        if (timeout_ms_ == 0 || !overlay_) {
            return;
        }
        if (lv_tick_elaps(last_activity_) >= timeout_ms_) {
            lv_obj_remove_flag(overlay_, LV_OBJ_FLAG_HIDDEN);
            if (!idle_fired_) {
                idle_fired_ = true;
                if (on_idle_) {
                    on_idle_();
                }
            }
        }
    }

private:
    lv_obj_t* overlay_{nullptr};
    uint32_t last_activity_{0};
    uint32_t timeout_ms_{0};
    bool idle_fired_{false};
    std::function<void()> on_idle_;
};

// Global keys: screenshot, help, and the Esc contract (short = back one
// level, long = exit). Everything else is left to the focused screen.
class ShortcutController {
public:
    ShortcutController(viewmodel::BaseViewModel& view_model,
                       AssetManager& assets,
                       ScreenManager& screens,
                       IdleBlanker& blanker)
        : view_model_(view_model), screens_(screens), blanker_(blanker),
          toast_(std::make_unique<view::widgets::Toast>(lv_layer_top(), view_model, assets)),
          help_popup_(std::make_unique<view::widgets::HelpPopup>(lv_layer_top(), view_model, assets)) {
        toast_->build();
        help_popup_->build();
        platform::set_global_key_listener(global_key_listener, this);
    }

    ~ShortcutController() {
        platform::clear_global_key_listener(global_key_listener, this);
    }

private:
    bool handle_key(uint32_t key, bool long_pressed) {
        blanker_.note_activity();

        if (key == platform::kKeyExport) {
            if (!long_pressed) {
                if (auto* screen = screens_.current()) {
                    screen->export_loot_now();
                }
            }
            return true;
        }

        if (key == platform::kKeyPrintScreen) {
            if (!long_pressed) {
                const auto result = platform::screenshot::capture_active_screen();
                if (result.success) {
                    LOG_INFO("screenshot saved: {}", result.path);
                    toast_->show_highlighted(
                        "Saved to ", result.path, "", view::widgets::ToastTone::Success, 5200, true);
                }
                else {
                    LOG_WARN("screenshot failed: {}", result.error);
                    toast_->show("Screenshot failed: " + result.error, view::widgets::ToastTone::Error, 3200);
                }
            }
            return true;
        }

        if (key == platform::kKeyHelp) {
            if (!long_pressed) {
                toast_->hide();
                if (help_popup_->visible()) {
                    help_popup_->hide();
                }
                else if (auto* screen = screens_.current()) {
                    help_popup_->show(screen->help_content());
                }
            }
            return true;
        }

        if (help_popup_->visible()) {
            if (key == LV_KEY_ESC && !long_pressed) {
                help_popup_->hide();
            }
            return true;
        }

        if (key != LV_KEY_ESC) {
            return false;
        }

        if (long_pressed) {
            toast_->hide();
            view_model_.request_quit();
            return true;
        }

        toast_->hide();
        auto* screen = screens_.current();
        if (screen && screen->handle_back()) {
            return true;
        }
        if (!screens_.pop()) {
            toast_->show_persistent_highlighted(
                "Hold ", "ESC", " to exit", view::widgets::ToastTone::Warning);
        }
        return true;
    }

    static bool global_key_listener(uint32_t key, const char*, bool long_pressed, void* user_data) {
        auto* controller = static_cast<ShortcutController*>(user_data);
        return controller && controller->handle_key(key, long_pressed);
    }

    viewmodel::BaseViewModel& view_model_;
    ScreenManager& screens_;
    IdleBlanker& blanker_;
    std::unique_ptr<view::widgets::Toast> toast_;
    std::unique_ptr<view::widgets::HelpPopup> help_popup_;
};

#if !USE_DESKTOP
lv_display_t* init_device_display() {
#if APP_USE_DRM
    auto* display = lv_linux_drm_create();
    if (!display) {
        return nullptr;
    }

    if (lv_linux_drm_set_file(display, APP_DRM_DEVICE, APP_DRM_CONNECTOR_ID) != LV_RESULT_OK) {
        lv_display_delete(display);
        return nullptr;
    }

    platform::init_key_input(display);
    return display;
#else
    const std::string framebuffer = platform::detect_framebuffer_device(APP_FRAMEBUFFER_DEVICE);
    if (framebuffer.empty()) {
        LOG_ERROR("no panel framebuffer found in /proc/fb and no fallback configured");
        return nullptr;
    }
    LOG_INFO("framebuffer: {}", framebuffer);

    auto* display = lv_linux_fbdev_create();
    if (!display) {
        return nullptr;
    }

    if (lv_linux_fbdev_set_file(display, framebuffer.c_str()) != LV_RESULT_OK) {
        lv_display_delete(display);
        return nullptr;
    }

    platform::init_key_input(display);
    return display;
#endif
}
#endif

lv_display_rotation_t to_rotation(int32_t degrees) {
    switch (degrees) {
    case 90:
        return LV_DISPLAY_ROTATION_90;
    case 180:
        return LV_DISPLAY_ROTATION_180;
    case 270:
        return LV_DISPLAY_ROTATION_270;
    default:
        return LV_DISPLAY_ROTATION_0;
    }
}

} // namespace

int Application::run() {
    logger::Logger::init();
    logger::Logger::set_tag("threatmatrix");
    std::signal(SIGINT, handle_interrupt);
    std::signal(SIGTERM, handle_interrupt);

    lv_init();
    lv_delay_set_cb(os_delay);

    AssetManager assets;
    for (const auto& root : assets.roots()) {
        LOG_INFO("asset root: {}", root.string());
    }

    const std::string config_path = platform::config_file_path();
    SettingsStore settings(config_path);
    std::string settings_error;
    if (!settings.load(settings_error)) {
        LOG_WARN("settings not loaded from {}: {}; using defaults", config_path, settings_error);
    }
    app::i18n::set_language(settings.settings().language);

    // A previous launch may have died with supervised jobs or a monitor VIF
    // still alive. Clean up by recorded PID + start time (never pkill by
    // name) and restore the dedicated radio to managed mode.
    const auto stale_jobs = platform::cleanup_stale_jobs();
    if (!stale_jobs.empty()) {
        LOG_INFO("cleaned up {} stale child job(s) from a previous run", stale_jobs.size());
    }
    platform::recover_stale_radio_state();

    viewmodel::BaseViewModel view_model;
    view_model.set_dark_mode(settings.settings().dark_mode());

    const auto accent_color_for = [](model::AccentThemeId id) -> lv_color_t {
        switch (id) {
        case model::AccentThemeId::Orange:
            return lv_color_hex(view::color::kAccentOrange);
        case model::AccentThemeId::Teal:
            return lv_color_hex(view::color::kAccentTeal);
        case model::AccentThemeId::Blue:
            return lv_color_hex(view::color::kAccentBlue);
        case model::AccentThemeId::Violet:
            return lv_color_hex(view::color::kAccentViolet);
        case model::AccentThemeId::Emerald:
            return lv_color_hex(view::color::kAccentEmerald);
        case model::AccentThemeId::Amber:
            return lv_color_hex(view::color::kAccentAmber);
        case model::AccentThemeId::Cyan:
            return lv_color_hex(view::color::kAccentCyan);
        case model::AccentThemeId::Pink:
        default:
            return lv_color_hex(view::color::kAccentPink);
        }
    };
    (void)accent_color_for;
    view::reactive::set_theme_accent(accent_color_for(settings.settings().accent_theme));
    view_model.set_accent(accent_color_for(settings.settings().accent_theme));

#if USE_DESKTOP
    DesktopSimulatorFrame simulator_frame(assets);
    auto* display = simulator_frame.display();
#else
    auto* display = init_device_display();
#endif
    if (!display) {
        LOG_ERROR("failed to initialize display");
        return 1;
    }

    auto* standard_font = assets.load_standard_font(14);
    view::apply_lvgl_theme(
        display, view_model.is_dark_mode(), standard_font ? standard_font : LV_FONT_DEFAULT);

#if USE_DESKTOP
    simulator_frame.bind_dark_mode(view_model.dark_mode_subject());
#endif

    IdleBlanker blanker;

    const auto apply_settings = [&](const model::Settings& current) {
        view_model.set_dark_mode(current.dark_mode());
        const lv_color_t accent = accent_color_for(current.accent_theme);
        view::reactive::set_theme_accent(accent);
        view_model.set_accent(accent);
        blanker.set_timeout_seconds(current.screen_timeout_seconds);

        std::string brightness_error;
        if (!platform::set_brightness_percent(current.brightness_percent, brightness_error)) {
            LOG_INFO("brightness not applied: {}", brightness_error);
        }

#if USE_DESKTOP
        if (current.rotation_degrees != 0) {
            LOG_INFO("rotation {} is applied on the device build only", current.rotation_degrees);
        }
#else
        lv_display_set_rotation(display, to_rotation(current.rotation_degrees));
#endif
    };
    settings.add_listener(apply_settings);
    apply_settings(settings.settings());

    ScreenManager screen_manager(view_model, assets, settings);
    screen_manager.start();
    ShortcutController shortcuts(view_model, assets, screen_manager, blanker);

    model::Language applied_language = app::i18n::active_language();
    settings.add_listener([&](const model::Settings& current) {
        app::i18n::set_language(current.language);
        if (app::i18n::active_language() == applied_language) {
            return;
        }
        applied_language = app::i18n::active_language();
        lv_async_call([](void* data) { static_cast<ScreenManager*>(data)->restart(); }, &screen_manager);
    });
    lv_timer_create([](lv_timer_t*) { platform::run_due_scheduled_payloads(); }, 5000, nullptr);
    blanker.set_on_idle([&] {
        if (!settings.settings().pin_enabled) {
            return;
        }
        // Idle screen timeout doubles as auto-lock when a PIN is set; do not
        // stack a second lock screen on top of an existing one.
        if (dynamic_cast<screen::PinLockScreen*>(screen_manager.current()) != nullptr) {
            return;
        }
        screen_manager.push_pin_lock();
    });

    if (!settings.settings().first_run_ack) {
        screen_manager.push_first_run([&settings] {
            std::string error;
            if (!settings.update([](model::Settings& next) { next.first_run_ack = true; }, error)) {
                LOG_WARN("could not persist first-run acknowledgement: {}", error);
            }
        });
    }
    if (settings.settings().pin_enabled) {
        screen_manager.push_pin_lock();
    }

    bool running = true;
    auto* quit_observer =
        lv_subject_add_observer(view_model.quit_requested_subject(), quit_requested_observer, &running);

    LOG_INFO("LVGL app started at {}x{}",
             lv_display_get_horizontal_resolution(display),
             lv_display_get_vertical_resolution(display));

    while (running && g_interrupted == 0
#if USE_DESKTOP
           && simulator_frame.process_events()
#endif
    ) {
        lv_timer_handler();
        blanker.update();
        lv_delay_ms(5);
    }

    if (quit_observer) {
        lv_observer_remove(quit_observer);
    }

    return 0;
}

} // namespace app
