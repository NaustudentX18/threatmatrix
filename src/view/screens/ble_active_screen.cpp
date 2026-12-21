/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "ble_active_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "capabilities.h"
#include "focus_list.h"
#include "theme.h"
#include "ui_const.h"

#include <filesystem>

namespace screen {
namespace {

constexpr BleActiveScreen::Mode kModes[] = {
    {"Beacon test", "beacon", ""},
    {"Spam (4 families)", "spam", ""},
    {"Replay sample advert", "replay", "07ff4c0012020003"},
};

} // namespace

BleActiveScreen::BleActiveScreen(ModuleContext& context) : ModuleScreen(context) {
}

BleActiveScreen::~BleActiveScreen() {
    stop_module();
}

void BleActiveScreen::start_module() {
    if (!platform::binary_exists("python3")) {
        set_state(State::Failed, "`python3` is not installed.");
        return;
    }
    std::string helper = assets().resolve("scripts/ble_advertise.py").string();
    if (!std::filesystem::exists(helper)) {
        helper = "/usr/share/threatmatrix/scripts/ble_advertise.py";
    }
    if (!std::filesystem::exists(helper)) {
        set_state(State::Failed, "BLE advertising helper script is missing.");
        return;
    }
    set_state(State::Running, "");
}

void BleActiveScreen::stop_module() {
    runner_.stop();
}

void BleActiveScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_obj_set_height(status_label_, 14);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_label_set_text(status_label_, "ENTER start advert (30s); ESC stops");

    list_ = std::make_unique<view::widgets::FocusList>(module_area, view_model(), assets(), group());
    list_->build();
    lv_obj_set_height(list_->root(), 62);
    lv_obj_align(list_->root(), LV_ALIGN_TOP_MID, 0, 16);
    for (std::size_t i = 0; i < sizeof(kModes) / sizeof(kModes[0]); ++i) {
        list_->add_row(kModes[i].title, kModes[i].mode, true, view::ICON_BLUETOOTH);
    }
    list_->set_on_activate([this](int32_t index) { start_mode(index); });

    log_label_ = lv_label_create(module_area);
    lv_obj_set_pos(log_label_, 4, 82);
    lv_obj_set_size(log_label_, 312, 52);
    lv_label_set_long_mode(log_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(log_label_, face, 0);
    reactive::bind_theme(log_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
}

bool BleActiveScreen::handle_back() {
    runner_.stop();
    return false;
}

void BleActiveScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<BleActiveScreen*>(owner)->on_output(text, exited);
}

void BleActiveScreen::on_output(const std::string& text, bool exited) {
    if (output_.size() < 64 * 1024) {
        output_ += text;
    }
    auto trim = [](std::string value) {
        while (!value.empty() && (value.back() == '\n' || value.back() == '\r' || value.back() == ' ')) {
            value.pop_back();
        }
        return value;
    };
    std::string line;
    std::size_t cursor = output_.size() > 1024 ? output_.size() - 1024 : 0;
    while (cursor < output_.size()) {
        const std::size_t newline = output_.find('\n', cursor);
        if (newline == std::string::npos) {
            break;
        }
        const std::string candidate = trim(output_.substr(cursor, newline - cursor));
        if (!candidate.empty()) {
            line = candidate;
        }
        cursor = newline + 1;
    }
    if (line.empty()) {
        line = trim(output_.substr(cursor));
    }
    if (status_label_ && !line.empty()) {
        lv_label_set_text(status_label_, line.substr(0, 120).c_str());
    }
    if (log_label_) {
        std::string log = trim(output_);
        if (log.size() > 300) {
            log = log.substr(log.size() - 300);
        }
        lv_label_set_text(log_label_, log.c_str());
    }
    if (exited && status_label_ && line.empty()) {
        lv_label_set_text(status_label_, "Advertisement stopped");
    }
}

void BleActiveScreen::start_mode(int32_t index) {
    if (index < 0 || static_cast<std::size_t>(index) >= sizeof(kModes) / sizeof(kModes[0])) {
        return;
    }
    runner_.stop();
    output_.clear();
    std::string helper = assets().resolve("scripts/ble_advertise.py").string();
    if (!std::filesystem::exists(helper)) {
        helper = "/usr/share/threatmatrix/scripts/ble_advertise.py";
    }
    const auto& mode = kModes[static_cast<std::size_t>(index)];
    std::vector<std::string> argv = {"python3", helper, "--mode", mode.mode, "--seconds", "30"};
    if (mode.hex[0] != '\0') {
        argv.push_back("--hex");
        argv.push_back(mode.hex);
    }
    if (!runner_.start(argv, &BleActiveScreen::on_output_trampoline, this, {}, true)) {
        if (status_label_) {
            lv_label_set_text(status_label_, "Could not start advertising");
        }
        return;
    }
    if (status_label_) {
        lv_label_set_text(status_label_, "Starting advert ...");
    }
}

std::unique_ptr<ModuleScreen> create_ble_active_screen(ModuleContext& context) {
    return std::make_unique<BleActiveScreen>(context);
}

} // namespace screen
