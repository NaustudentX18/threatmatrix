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

struct HelpRow {
    std::string key;
    std::string action;
};

struct HelpContent {
    std::string title;
    std::vector<HelpRow> rows;
};

// Modal key reference. The owning screen supplies the rows that apply to it.
class HelpPopup : public BaseWidgets {
public:
    HelpPopup(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

    void build() override;
    void show(const HelpContent& content);
    void hide();
    bool visible() const;

private:
    void apply_theme();
    static void backdrop_clicked_cb(lv_event_t* event);
    static void theme_observer_cb(lv_observer_t* observer, lv_subject_t* subject);

    viewmodel::BaseViewModel& view_model_;
    app::AssetManager& assets_;
    lv_obj_t* panel_{nullptr};
    lv_obj_t* title_{nullptr};
    lv_obj_t* rows_container_{nullptr};
    lv_obj_t* footer_{nullptr};
    lv_obj_t* previous_focus_{nullptr};
};

} // namespace view::widgets
