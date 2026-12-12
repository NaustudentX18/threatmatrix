/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "settings.h"

#include <functional>
#include <string>
#include <vector>

namespace app {

// Owns the persisted settings and notifies listeners when they change.
// Listeners run on the calling thread, which is the UI thread.
class SettingsStore {
public:
    using Listener = std::function<void(const model::Settings&)>;

    explicit SettingsStore(std::string path);

    // Returns false when the file is missing or invalid; settings keep their
    // defaults and error explains why.
    bool load(std::string& error);

    const model::Settings& settings() const;

    // Applies mutate to a copy, saves it, and notifies listeners on success.
    bool update(const std::function<void(model::Settings&)>& mutate, std::string& error);

    void add_listener(Listener listener);

private:
    void notify() const;

    std::string path_;
    model::Settings settings_;
    std::vector<Listener> listeners_;
};

} // namespace app
