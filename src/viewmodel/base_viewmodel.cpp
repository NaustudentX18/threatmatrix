/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "base_viewmodel.h"

namespace viewmodel {

BaseViewModel::BaseViewModel()
    : dark_mode_subject_(true), quit_requested_subject_(false), accent_subject_(lv_color_hex(0xe74670)) {
}

BaseViewModel::~BaseViewModel() = default;

lv_subject_t* BaseViewModel::dark_mode_subject() {
    return dark_mode_subject_.native();
}

lv_subject_t* BaseViewModel::quit_requested_subject() {
    return quit_requested_subject_.native();
}

bool BaseViewModel::is_dark_mode() const {
    return dark_mode_subject_.value();
}

void BaseViewModel::set_dark_mode(bool enabled) {
    dark_mode_subject_.set(enabled);
}

void BaseViewModel::set_accent(lv_color_t accent) {
    accent_subject_.set(accent);
}

void BaseViewModel::request_quit() {
    quit_requested_subject_.set(true);
}

lv_subject_t* BaseViewModel::accent_subject() {
    return accent_subject_.native();
}

} // namespace viewmodel
