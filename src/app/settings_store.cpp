/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings_store.h"

#include "application_config.h"

#include <utility>

namespace app {

SettingsStore::SettingsStore(std::string path) : path_(std::move(path)) {
}

bool SettingsStore::load(std::string& error) {
    model::Settings loaded;
    if (!load_settings(path_, loaded, error)) {
        settings_ = model::Settings{};
        return false;
    }
    settings_ = loaded;
    return true;
}

const model::Settings& SettingsStore::settings() const {
    return settings_;
}

bool SettingsStore::update(const std::function<void(model::Settings&)>& mutate, std::string& error) {
    if (!mutate) {
        error = "no change requested";
        return false;
    }

    model::Settings next = settings_;
    mutate(next);
    if (!save_settings(path_, next, error)) {
        return false;
    }

    settings_ = next;
    notify();
    return true;
}

void SettingsStore::add_listener(Listener listener) {
    if (listener) {
        listeners_.push_back(std::move(listener));
    }
}

void SettingsStore::notify() const {
    for (const auto& listener : listeners_) {
        listener(settings_);
    }
}

} // namespace app
