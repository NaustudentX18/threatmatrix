/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_viewmodel.h"
#include "base_widget.h"

#include <string>
#include <vector>

namespace app {
class AssetManager;
}

namespace view::widgets {

struct NavHint {
    std::string key;
    std::string action;
};

// Bottom hint bar. Shows what the keys do on the current screen; it is not a
// row of buttons, because every action is reachable from the keyboard.
class NavBar : public BaseWidgets {
public:
    NavBar(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets);
    ~NavBar() override;

    void build() override;
    void set_hints(std::vector<NavHint> hints);

private:
    viewmodel::BaseViewModel& view_model_;
    app::AssetManager& assets_;
    lv_obj_t* hints_row_{nullptr};
    std::vector<NavHint> hints_;
};

} // namespace view::widgets
