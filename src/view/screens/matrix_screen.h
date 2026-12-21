/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "feed_source.h"
#include "module_screen.h"
#include "process_runner.h"
#include "rssi_chart.h"
#include "spectrum_pipeline.h"
#include "spectrum_widget.h"
#include "waterfall_widget.h"

#include <memory>
#include <string>
#include <vector>

namespace screen {

// The M2 visualisation engine, wired together: a live Wi-Fi RSSI chart fed by
// `iw dev <iface> link` (real telemetry) and a spectrum trace plus waterfall
// fed by the deterministic synthetic source (labelled SYNTHETIC on screen - no
// RF front-end is attached, so the UI never pretends it is measured data).
class MatrixScreen : public ModuleScreen {
public:
    explicit MatrixScreen(ModuleContext& context);
    ~MatrixScreen() override;

protected:
    void start_module() override;
    void stop_module() override;
    void build_module(lv_obj_t* module_area) override;

private:
    void tick_feed();
    void tick_iw();
    void start_iw_poll();
    void on_iw_update(const std::string& text, bool exited);
    void refresh_rssi_label();
    void toggle_focus();
    void apply_layout();
    void create_plot_widgets();

    static void feed_timer_cb(lv_timer_t* timer);
    static void iw_timer_cb(lv_timer_t* timer);
    static void iw_output_trampoline(void* owner, const std::string& text, bool exited);
    static void key_cb(lv_event_t* event);

    model::SyntheticFeed synthetic_;
    model::SpectrumPipeline pipeline_;
    model::IwLinkFeed iw_feed_;
    platform::ProcessRunner iw_runner_;
    lv_timer_t* feed_timer_{nullptr};
    lv_timer_t* iw_timer_{nullptr};

    std::unique_ptr<view::widgets::SpectrumWidget> spectrum_;
    std::unique_ptr<view::widgets::WaterfallWidget> waterfall_;
    std::unique_ptr<view::widgets::RssiChart> rssi_chart_;
    lv_obj_t* rssi_label_{nullptr};
    lv_obj_t* rf_label_{nullptr};
    lv_obj_t* axis_label_{nullptr};
    lv_obj_t* focus_target_{nullptr};
    lv_obj_t* module_area_{nullptr};
    bool focus_mode_{false};

    std::vector<float> sample_buffer_;
    std::string interface_;
    std::string iw_path_;
    std::string iw_accum_;
    std::string last_ssid_;
    int32_t last_dbm_{0};
    bool iw_available_{false};
    bool has_link_{false};
};

std::unique_ptr<ModuleScreen> create_matrix_screen(ModuleContext& context);

} // namespace screen
