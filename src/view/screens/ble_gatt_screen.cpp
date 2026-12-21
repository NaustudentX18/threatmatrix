/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "ble_gatt_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "capabilities.h"
#include "focus_list.h"
#include "theme.h"
#include "ui_const.h"

#include <filesystem>
#include <sstream>

namespace screen {
namespace {

std::string helper_path(app::AssetManager& assets, const char* name) {
    std::string helper = assets.resolve(std::string("scripts/") + name).string();
    if (!std::filesystem::exists(helper)) {
        helper = std::string("/usr/share/threatmatrix/scripts/") + name;
    }
    return helper;
}

} // namespace

BleGattScreen::BleGattScreen(ModuleContext& context) : ModuleScreen(context) {
}

BleGattScreen::~BleGattScreen() {
    stop_module();
}

void BleGattScreen::start_module() {
    if (!platform::binary_exists("python3")) {
        set_state(State::Failed, "`python3` is not installed.");
        return;
    }
    const std::string scan_helper = helper_path(assets(), "ble_scan.py");
    if (!std::filesystem::exists(scan_helper)) {
        set_state(State::Failed, "BLE scanner helper script is missing.");
        return;
    }
    output_.clear();
    phase_ = Phase::Scan;
    set_state(State::Running, "");
    if (status_label_) {
        lv_label_set_text(status_label_, "Scanning BLE targets (6s) ...");
    }
    if (!runner_.start({"python3", scan_helper, "--seconds", "6"},
                       &BleGattScreen::on_output_trampoline,
                       this,
                       {},
                       true)) {
        set_state(State::Failed, "Could not start BLE scan for GATT targets.");
    }
}

void BleGattScreen::stop_module() {
    runner_.stop();
}

void BleGattScreen::build_module(lv_obj_t* module_area) {
    const lv_font_t* font = assets().load_standard_font(10, app::StandardFontWeight::Regular);
    const lv_font_t* face = font ? font : &lv_font_montserrat_10;

    status_label_ = lv_label_create(module_area);
    lv_obj_set_pos(status_label_, 4, 1);
    lv_obj_set_width(status_label_, 312);
    lv_obj_set_height(status_label_, 14);
    lv_label_set_long_mode(status_label_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(status_label_, face, 0);
    reactive::bind_theme(status_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);

    list_ = std::make_unique<view::widgets::FocusList>(module_area, view_model(), assets(), group());
    list_->build();
    lv_obj_set_height(list_->root(), 116);
    lv_obj_align(list_->root(), LV_ALIGN_TOP_MID, 0, 16);
    list_->set_on_activate([this](int32_t index) { run_gatt(index); });

    detail_label_ = lv_label_create(module_area);
    lv_obj_set_pos(detail_label_, 4, 18);
    lv_obj_set_size(detail_label_, 312, 116);
    lv_label_set_long_mode(detail_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(detail_label_, face, 0);
    reactive::bind_theme(detail_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_obj_add_flag(detail_label_, LV_OBJ_FLAG_HIDDEN);
}

bool BleGattScreen::handle_back() {
    if (detail_label_ && !lv_obj_has_flag(detail_label_, LV_OBJ_FLAG_HIDDEN)) {
        lv_obj_add_flag(detail_label_, LV_OBJ_FLAG_HIDDEN);
        if (list_) {
            lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
            list_->focus_selected();
        }
        return true;
    }
    return false;
}

void BleGattScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<BleGattScreen*>(owner)->on_output(text, exited);
}

void BleGattScreen::on_output(const std::string& text, bool exited) {
    if (output_.size() < 256 * 1024) {
        output_ += text;
    }
    if (phase_ == Phase::Result) {
        if (gatt_output_.size() < 64 * 1024) {
            gatt_output_ += text;
        }
        if (exited) {
            std::string shown = gatt_output_;
            if (shown.size() > 340) {
                shown = shown.substr(0, 337) + "...";
            }
            show_result(shown.empty() ? "No GATT output." : shown);
        }
        return;
    }
    if (exited) {
        populate();
    }
}

void BleGattScreen::populate() {
    devices_ = model::parse_ble_scan(output_);
    if (!list_) {
        return;
    }
    list_->clear();
    for (const auto& device : devices_) {
        const std::string title = device.name.empty() ? device.address : device.address + " " + device.name;
        std::ostringstream value;
        if (device.rssi != 0) {
            value << device.rssi << "dBm";
        }
        if (!device.address_type.empty()) {
            value << " " << device.address_type;
        }
        list_->add_row(title, value.str(), true, view::ICON_BLUETOOTH);
    }
    if (devices_.empty()) {
        if (status_label_) {
            lv_label_set_text(status_label_, "No BLE devices found. Press ESC to exit.");
        }
        return;
    }
    list_->focus_selected();
    if (status_label_) {
        const std::string status = std::to_string(devices_.size()) + " devices; ENTER enumerate GATT";
        lv_label_set_text(status_label_, status.c_str());
    }
}

void BleGattScreen::run_gatt(int32_t index) {
    if (phase_ == Phase::Result || runner_.running() || index < 0 ||
        static_cast<std::size_t>(index) >= devices_.size()) {
        return;
    }
    const std::string gatt_helper = helper_path(assets(), "ble_gatt.py");
    if (!std::filesystem::exists(gatt_helper)) {
        show_result("GATT helper script is missing.");
        return;
    }
    const auto& device = devices_[static_cast<std::size_t>(index)];
    phase_ = Phase::Result;
    gatt_output_.clear();
    if (status_label_) {
        lv_label_set_text(status_label_, "GATT enumerate + read ...");
    }
    if (list_) {
        lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    }
    if (detail_label_) {
        lv_label_set_text(detail_label_, "Connecting and enumerating GATT ...");
        lv_obj_remove_flag(detail_label_, LV_OBJ_FLAG_HIDDEN);
    }
    if (!runner_.start({"python3",
                        gatt_helper,
                        "--address",
                        device.address,
                        "--action",
                        "list",
                        "--read-all",
                        "--seconds",
                        "4"},
                       &BleGattScreen::on_output_trampoline,
                       this,
                       {},
                       true)) {
        show_result("Could not start GATT enumeration.");
    }
}

void BleGattScreen::show_result(const std::string& text) {
    phase_ = Phase::Scan;
    if (status_label_) {
        lv_label_set_text(status_label_, "GATT result (ENTER back)");
    }
    if (detail_label_) {
        lv_label_set_text(detail_label_, text.c_str());
        lv_obj_remove_flag(detail_label_, LV_OBJ_FLAG_HIDDEN);
    }
}

std::unique_ptr<ModuleScreen> create_ble_gatt_screen(ModuleContext& context) {
    return std::make_unique<BleGattScreen>(context);
}

} // namespace screen
