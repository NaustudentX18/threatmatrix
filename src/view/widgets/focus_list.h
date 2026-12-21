/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_viewmodel.h"
#include "base_widget.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace app {
class AssetManager;
}

namespace view::widgets {

// Keyboard-first vertical list. Rows are focusable objects in the default
// LVGL group: Up/Down move, Enter activates, Left/Right adjust. Every menu,
// module list and settings list in the shell is one of these.
class FocusList : public BaseWidgets {
public:
    enum class RowTone {
        Default,
        Accent,
        Success,
        Warning,
        Error,
        Muted,
    };

    // `group` is the focus group the rows are registered in; pass the owning
    // screen's group so keys cannot reach another screen's rows. Falls back
    // to the default group when null.
    FocusList(lv_obj_t* parent,
              viewmodel::BaseViewModel& view_model,
              app::AssetManager& assets,
              lv_group_t* group = nullptr);
    ~FocusList() override;

    void build() override;

    // Returns the new row's index. `glyph` is an optional Phosphor-Fill.ttf
    // codepoint string (see ui_const.h); empty renders no icon.
    int32_t add_row(const std::string& title, const std::string& value = "", bool enabled = true,
                    const char* glyph = "");
    // Visual section heading; not focusable and does not count as a row.
    void add_header(const std::string& title);
    void clear();
    void set_row_value(int32_t index, const std::string& value);
    void set_row_title(int32_t index, const std::string& title);
    void set_row_value_tone(int32_t index, RowTone tone);

    int32_t row_count() const;
    int32_t selected() const;
    void set_selected(int32_t index);
    // Moves keyboard focus to the selected row.
    void focus_selected();

    void set_on_activate(std::function<void(int32_t)> callback);
    // direction is -1 (Left) or +1 (Right).
    void set_on_adjust(std::function<void(int32_t, int)> callback);
    void set_on_selection_changed(std::function<void(int32_t)> callback);

private:
    struct Row {
        lv_obj_t* object{nullptr};
        lv_obj_t* icon{nullptr};
        lv_obj_t* title{nullptr};
        lv_obj_t* value{nullptr};
        bool enabled{true};
        RowTone tone{RowTone::Default};
    };

    int32_t index_of(const lv_obj_t* object) const;

    static void row_key_cb(lv_event_t* event);
    static void row_clicked_cb(lv_event_t* event);
    static void row_focused_cb(lv_event_t* event);

    viewmodel::BaseViewModel& view_model_;
    app::AssetManager& assets_;
    lv_group_t* group_{nullptr};
    std::vector<Row> rows_;
    int32_t selected_{0};
    std::function<void(int32_t)> on_activate_;
    std::function<void(int32_t, int)> on_adjust_;
    std::function<void(int32_t)> on_selection_changed_;
};

} // namespace view::widgets
