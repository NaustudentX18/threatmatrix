/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_screen.h"
#include "shell_context.h"
#include "linux_input.h"

#include <memory>
#include <string>
#include <vector>

namespace view::widgets {
class FocusList;
class Toast;
}

namespace screen {

// Read-only browser for the loot root: lists saved scans (wifi, ble, network,
// ir, ...) with their size, opens text/CSV/JSON previews on Enter, and returns
// with ESC. Captures are never loaded whole (preview is capped).
class LootScreen : public BaseScreen {
  public:
    explicit LootScreen(ShellContext& context);
    ~LootScreen() override;

    bool handle_back() override;
    void export_loot_now() override;

  protected:
    void build_content(lv_obj_t* content) override;
    void on_resume() override;

  private:
    struct Entry {
        std::string path;
        std::string display;
        std::uintmax_t size{0};
    };
    void rebuild();
    void preview(int32_t index);
    void export_all();

    ShellContext& context_;
    std::vector<Entry> entries_;
    std::unique_ptr<view::widgets::FocusList> list_;
    std::unique_ptr<view::widgets::Toast> toast_;
    lv_obj_t* status_label_{nullptr};
    lv_obj_t* preview_box_{nullptr};
    lv_obj_t* preview_label_{nullptr};
};

std::unique_ptr<BaseScreen> create_loot_screen(ShellContext& context);

} // namespace screen
