/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "ble_scan_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "capabilities.h"
#include "focus_list.h"
#include "loot.h"
#include "theme.h"
#include "ui_const.h"

#include <cstdio>
#include <filesystem>
#include <sstream>

namespace screen {
namespace {

std::string csv_quote(const std::string& value) {
    std::string out = "\"";
    for (char ch : value) {
        if (ch == '"') {
            out += "\"\"";
        }
        else {
            out += ch;
        }
    }
    out += "\"";
    return out;
}

std::string json_escape(const std::string& value) {
    std::string out;
    for (char ch : value) {
        if (ch == '"') {
            out += "\\\"";
        }
        else if (ch == '\\') {
            out += "\\\\";
        }
        else if (ch == '\n' || ch == '\r') {
            out += ' ';
        }
        else {
            out += ch;
        }
    }
    return out;
}

bool bluetooth_adapter_present() {
    std::error_code error;
    const std::filesystem::path root("/sys/class/bluetooth");
    if (!std::filesystem::is_directory(root, error)) {
        return false;
    }
    for (const auto& entry : std::filesystem::directory_iterator(root, error)) {
        if (error) {
            break;
        }
        if (entry.path().filename().string().rfind("hci", 0) == 0) {
            return true;
        }
    }
    return false;
}

} // namespace

BleScanScreen::BleScanScreen(ModuleContext& context) : ModuleScreen(context) {
}

BleScanScreen::~BleScanScreen() {
    stop_module();
}

void BleScanScreen::start_module() {
    if (!bluetooth_adapter_present()) {
        set_state(State::Unavailable, "No Bluetooth adapter found (/sys/class/bluetooth has no hci).");
        return;
    }
    if (!platform::binary_exists("btmgmt")) {
        set_state(State::Unavailable, "`btmgmt` not installed (package: bluez).");
        return;
    }
    output_.clear();
    set_state(State::Running, "");
    std::string helper = assets().resolve("scripts/ble_scan.py").string();
    if (!std::filesystem::exists(helper)) {
        helper = "/usr/share/threatmatrix/scripts/ble_scan.py";
    }
    if (platform::binary_exists("python3") && std::filesystem::exists(helper)) {
        if (status_label_) {
            lv_label_set_text(status_label_, "Scanning BLE with advert decode (12s) ...");
        }
        if (!runner_.start({"python3", helper, "--seconds", "12"},
                           &BleScanScreen::on_output_trampoline,
                           this,
                           {},
                           true)) {
            set_state(State::Failed, "Could not start BLE D-Bus scan.");
        }
        return;
    }
    if (status_label_) {
        lv_label_set_text(status_label_, "Scanning BLE (15s) ...");
    }
    const std::string script =
        "export PATH=\"$PATH:/usr/local/sbin:/usr/sbin:/sbin\"; "
        "rfkill unblock bluetooth 2>/dev/null; hciconfig hci0 up >/dev/null 2>&1; "
        "btmgmt power on >/dev/null 2>&1; btmgmt le on >/dev/null 2>&1; timeout 15 btmgmt find 2>&1";
    if (!runner_.start({"/bin/sh", "-c", script}, &BleScanScreen::on_output_trampoline, this, {}, true)) {
        set_state(State::Failed, "Could not start btmgmt scan.");
    }
}

void BleScanScreen::stop_module() {
    runner_.stop();
}

void BleScanScreen::build_module(lv_obj_t* module_area) {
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
    lv_obj_set_height(list_->root(), 92);
    lv_obj_align(list_->root(), LV_ALIGN_TOP_MID, 0, 16);
    list_->set_on_activate([this](int32_t index) { show_detail(index); });

    detail_label_ = lv_label_create(module_area);
    lv_obj_set_pos(detail_label_, 4, 18);
    lv_obj_set_size(detail_label_, 312, 88);
    lv_label_set_long_mode(detail_label_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_font(detail_label_, face, 0);
    reactive::bind_theme(detail_label_, view_model().dark_mode_subject(), reactive::ThemeRole::Text);
    lv_obj_add_flag(detail_label_, LV_OBJ_FLAG_HIDDEN);
}

bool BleScanScreen::handle_back() {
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

void BleScanScreen::on_output_trampoline(void* owner, const std::string& text, bool exited) {
    static_cast<BleScanScreen*>(owner)->on_output(text, exited);
}

void BleScanScreen::on_output(const std::string& text, bool exited) {
    if (output_.size() < 256 * 1024) {
        output_ += text;
    }
    if (exited) {
        populate();
    }
}

void BleScanScreen::populate() {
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
        if (!device.beacon_type.empty()) {
            value << " " << device.beacon_type;
        }
        if (device.tracker) {
            value << " TRACKER";
        }
        const char* glyph = device.tracker ? view::ICON_SHIELD : view::ICON_BLUETOOTH;
        list_->add_row(title, value.str(), true, glyph);
    }
    if (devices_.empty()) {
        if (status_label_) {
            std::string message = "No BLE devices found";
            const std::size_t fail = output_.find("Unable");
            if (fail != std::string::npos || output_.find("failed") != std::string::npos) {
                const std::size_t begin = fail != std::string::npos ? fail : output_.find("failed");
                const std::size_t end = output_.find('\n', begin);
                message = output_.substr(begin, end == std::string::npos ? 100 : end - begin);
            }
            lv_label_set_text(status_label_, message.c_str());
        }
        return;
    }
    list_->focus_selected();
    std::string csv = "address,name,rssi_dbm,address_type,beacon_type,tracker,advert_hex\n";
    std::string jsonl;
    for (const auto& device : devices_) {
        csv += csv_quote(device.address) + "," + csv_quote(device.name) + "," + std::to_string(device.rssi) +
               "," + csv_quote(device.address_type) + "," + csv_quote(device.beacon_type) + "," +
               (device.tracker ? "true" : "false") + "," + csv_quote(device.advert_hex) + "\n";
        jsonl += "{\"address\":\"" + json_escape(device.address) + "\",\"name\":\"" +
                 json_escape(device.name) + "\",\"rssi_dbm\":" + std::to_string(device.rssi) +
                 ",\"address_type\":\"" + json_escape(device.address_type) + "\",\"beacon_type\":\"" +
                 json_escape(device.beacon_type) + "\",\"tracker\":" + (device.tracker ? "true" : "false") +
                 ",\"advert_hex\":\"" + json_escape(device.advert_hex) + "\"}\n";
    }
    const std::string csv_path = platform::new_loot_path("ble", "ble_scan", ".csv");
    const std::string json_path = platform::new_loot_path("ble", "ble_scan", ".jsonl");
    platform::write_loot_text(csv_path, csv);
    platform::write_loot_text(json_path, jsonl);
    if (status_label_) {
        const std::string status = std::to_string(devices_.size()) + " devices (saved to Loot)";
        lv_label_set_text(status_label_, status.c_str());
    }
}

void BleScanScreen::show_detail(int32_t index) {
    if (index < 0 || static_cast<std::size_t>(index) >= devices_.size() || !detail_label_) {
        return;
    }
    const auto& device = devices_[static_cast<std::size_t>(index)];
    std::string extra;
    if (!device.beacon_type.empty()) {
        extra += "\nBeacon: " + device.beacon_type;
    }
    if (device.tracker) {
        extra += "\nTRACKER DETECTED (AirTag/FindMy)";
    }
    char buffer[512]{};
    std::snprintf(buffer,
                  sizeof(buffer),
                  "Address: %s\nType: %s\nName: %s\nRSSI: %d dBm%s\nLoot: %s",
                  device.address.c_str(),
                  device.address_type.empty() ? "-" : device.address_type.c_str(),
                  device.name.empty() ? "(unknown)" : device.name.c_str(),
                  device.rssi,
                  extra.c_str(),
                  platform::loot_root().c_str());
    lv_label_set_text(detail_label_, buffer);
    lv_obj_remove_flag(detail_label_, LV_OBJ_FLAG_HIDDEN);
    if (list_) {
        lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
    }
}

std::unique_ptr<ModuleScreen> create_ble_scan_screen(ModuleContext& context) {
    return std::make_unique<BleScanScreen>(context);
}

} // namespace screen
