/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "subjects.h"

#include "lvgl.h"

namespace viewmodel {

// Shell-wide bindable state. Per-screen and per-module state lives in the
// screen's own view model; this only carries what every screen shares.
class BaseViewModel {
public:
    BaseViewModel();
    ~BaseViewModel();

    BaseViewModel(const BaseViewModel&) = delete;
    BaseViewModel& operator=(const BaseViewModel&) = delete;

    lv_subject_t* dark_mode_subject();
    lv_subject_t* quit_requested_subject();

    bool is_dark_mode() const;
    void set_dark_mode(bool enabled);

    void request_quit();

private:
    reactive::BoolSubject dark_mode_subject_;
    reactive::BoolSubject quit_requested_subject_;
};

} // namespace viewmodel
