/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"
#include "shell_context.h"

namespace screen {

// Startup/shutdown lock: asks for the configured 4-digit PIN and pops itself
// only on a matching salted SHA-256 hash. Short ESC is consumed so the lock
// cannot be skipped back to the shell.
class PinLockScreen : public BaseScreen {
  public:
    explicit PinLockScreen(ShellContext& context);
    ~PinLockScreen() override = default;

    bool handle_back() override;

  protected:
    void build_content(lv_obj_t* content) override;
    void on_open() override;

  private:
    void submit();
    static void ready_cb(lv_event_t* event);

    ShellContext& context_;
    lv_obj_t* input_{nullptr};
    lv_obj_t* message_{nullptr};
};

} // namespace screen
