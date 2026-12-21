/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "application_config.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <sys/stat.h>
#include <unistd.h>

namespace app {
namespace {

std::string trim(std::string value) {
    const auto is_not_space = [](unsigned char character) { return !std::isspace(character); };

    value.erase(value.begin(), std::find_if(value.begin(), value.end(), is_not_space));
    value.erase(std::find_if(value.rbegin(), value.rend(), is_not_space).base(), value.end());
    return value;
}

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

bool parse_bool(const std::string& value, bool& result) {
    const auto normalized = lowercase(trim(value));
    if (normalized == "yes" || normalized == "true" || normalized == "1") {
        result = true;
        return true;
    }
    if (normalized == "no" || normalized == "false" || normalized == "0") {
        result = false;
        return true;
    }
    return false;
}

bool parse_int(const std::string& value, int32_t& result) {
    const auto normalized = trim(value);
    if (normalized.empty()) {
        return false;
    }
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(normalized, &consumed);
        if (consumed != normalized.size()) {
            return false;
        }
        result = parsed;
        return true;
    }
    catch (const std::exception&) {
        return false;
    }
}

bool is_section_header(const std::string& line, std::string& name) {
    const auto normalized = trim(line);
    if (normalized.size() < 2 || normalized.front() != '[' || normalized.back() != ']') {
        return false;
    }
    name = lowercase(trim(normalized.substr(1, normalized.size() - 2)));
    return true;
}

bool is_key_line(const std::string& line, std::string& key) {
    const auto separator = line.find('=');
    if (separator == std::string::npos) {
        return false;
    }
    key = lowercase(trim(line.substr(0, separator)));
    return true;
}

// Minimal INI document that preserves comments, ordering and unknown keys.
class IniDocument {
public:
    bool load(const std::string& path, std::string& error) {
        lines_.clear();
        std::ifstream input(path);
        if (!input) {
            error = "could not open file";
            return false;
        }
        std::string line;
        while (std::getline(input, line)) {
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            lines_.push_back(line);
        }
        return true;
    }

    bool save(const std::string& path, std::string& error) const {
        const std::filesystem::path config_path(path);
        const auto parent = config_path.parent_path();
        if (!parent.empty()) {
            std::error_code filesystem_error;
            std::filesystem::create_directories(parent, filesystem_error);
            if (filesystem_error) {
                error = "could not create parent directory: " + filesystem_error.message();
                return false;
            }
        }

        // Atomic, private write: a crash or power loss must not leave a
        // truncated settings file (it carries PIN material), and the file is
        // 0600 because of that PIN hash/salt.
        const std::string temp = path + ".tmp." + std::to_string(static_cast<long long>(::getpid()));
        {
            std::ofstream output(temp, std::ios::trunc);
            if (!output) {
                error = "could not open file for writing";
                return false;
            }
            for (const auto& line : lines_) {
                output << line << '\n';
            }
            output.close();
            if (!output) {
                error = "failed while writing file";
                std::error_code remove_error;
                std::filesystem::remove(temp, remove_error);
                return false;
            }
        }
        ::chmod(temp.c_str(), 0600);
        std::error_code rename_error;
        std::filesystem::rename(temp, config_path, rename_error);
        if (rename_error) {
            error = "could not replace settings file: " + rename_error.message();
            std::error_code remove_error;
            std::filesystem::remove(temp, remove_error);
            return false;
        }
        return true;
    }

    const std::string* find(const std::string& section, const std::string& key) const {
        std::string current;
        for (const auto& line : lines_) {
            std::string name;
            if (is_section_header(line, name)) {
                current = name;
                continue;
            }
            if (current != section) {
                continue;
            }
            std::string candidate;
            if (is_key_line(line, candidate) && candidate == key) {
                const auto separator = line.find('=');
                return &line_value_cache(line, separator);
            }
        }
        return nullptr;
    }

    void set(const std::string& section, const std::string& key, const std::string& value) {
        const std::string entry = key + "=" + value;
        std::size_t section_start = lines_.size();
        std::size_t section_end = lines_.size();
        for (std::size_t index = 0; index < lines_.size(); ++index) {
            std::string name;
            if (!is_section_header(lines_[index], name)) {
                continue;
            }
            if (section_start != lines_.size() && section_end == lines_.size()) {
                section_end = index;
            }
            if (name == section) {
                section_start = index;
                section_end = lines_.size();
            }
        }

        if (section_start == lines_.size()) {
            if (!lines_.empty() && !trim(lines_.back()).empty()) {
                lines_.emplace_back();
            }
            lines_.push_back("[" + section + "]");
            lines_.push_back(entry);
            return;
        }

        for (std::size_t index = section_start + 1; index < section_end; ++index) {
            std::string candidate;
            if (is_key_line(lines_[index], candidate) && candidate == key) {
                lines_[index] = entry;
                return;
            }
        }

        lines_.insert(lines_.begin() + static_cast<std::ptrdiff_t>(section_end), entry);
    }

private:
    // find() needs a stable pointer into a value string; cache the last one.
    const std::string& line_value_cache(const std::string& line, std::size_t separator) const {
        cached_value_ = trim(line.substr(separator + 1));
        return cached_value_;
    }

    std::vector<std::string> lines_;
    mutable std::string cached_value_;
};

std::string bool_text(bool value) {
    return value ? "yes" : "no";
}

std::string accent_text(model::AccentThemeId theme) {
    switch (theme) {
    case model::AccentThemeId::Pink:
        return "pink";
    case model::AccentThemeId::Orange:
        return "orange";
    case model::AccentThemeId::Teal:
        return "teal";
    case model::AccentThemeId::Blue:
        return "blue";
    case model::AccentThemeId::Violet:
        return "violet";
    case model::AccentThemeId::Emerald:
        return "emerald";
    case model::AccentThemeId::Amber:
        return "amber";
    case model::AccentThemeId::Cyan:
        return "cyan";
    }
    return "pink";
}

} // namespace

bool load_settings(const std::string& path, model::Settings& settings, std::string& error) {
    error.clear();
    IniDocument document;
    if (!document.load(path, error)) {
        return false;
    }

    const auto read_bool = [&](const char* section, const char* key, bool& target) {
        const auto* value = document.find(section, key);
        if (!value) {
            return true;
        }
        if (!parse_bool(*value, target)) {
            error = std::string("invalid value for ") + section + "." + key;
            return false;
        }
        return true;
    };

    const auto read_int = [&](const char* section, const char* key, int32_t& target) {
        const auto* value = document.find(section, key);
        if (!value) {
            return true;
        }
        if (!parse_int(*value, target)) {
            error = std::string("invalid value for ") + section + "." + key;
            return false;
        }
        return true;
    };

    if (const auto* colour_mode = document.find("display", "colour_mode")) {
        const auto normalized = lowercase(trim(*colour_mode));
        if (normalized == "dark" || normalized == "light") {
            settings.color_mode = normalized == "dark" ? model::ColorMode::Dark : model::ColorMode::Light;
        }
        else {
            bool dark = false;
            if (!parse_bool(normalized, dark)) {
                error = "invalid value for display.colour_mode";
                return false;
            }
            settings.color_mode = dark ? model::ColorMode::Dark : model::ColorMode::Light;
        }
    }
    else if (const auto* legacy = document.find("application", "dark_mode")) {
        // Files written by the template scaffold.
        bool dark = false;
        if (!parse_bool(*legacy, dark)) {
            error = "invalid value for application.dark_mode";
            return false;
        }
        settings.color_mode = dark ? model::ColorMode::Dark : model::ColorMode::Light;
    }

    if (const auto* accent = document.find("display", "accent")) {
        const auto normalized = lowercase(trim(*accent));
        if (normalized == "pink") {
            settings.accent_theme = model::AccentThemeId::Pink;
        }
        else if (normalized == "orange") {
            settings.accent_theme = model::AccentThemeId::Orange;
        }
        else if (normalized == "teal") {
            settings.accent_theme = model::AccentThemeId::Teal;
        }
        else if (normalized == "blue") {
            settings.accent_theme = model::AccentThemeId::Blue;
        }
        else if (normalized == "violet") {
            settings.accent_theme = model::AccentThemeId::Violet;
        }
        else if (normalized == "emerald") {
            settings.accent_theme = model::AccentThemeId::Emerald;
        }
        else if (normalized == "amber") {
            settings.accent_theme = model::AccentThemeId::Amber;
        }
        else if (normalized == "cyan") {
            settings.accent_theme = model::AccentThemeId::Cyan;
        }
        else {
            error = "invalid value for display.accent";
            return false;
        }
    }

    if (!read_int("display", "brightness", settings.brightness_percent) ||
        !read_int("display", "screen_timeout", settings.screen_timeout_seconds) ||
        !read_int("display", "rotation", settings.rotation_degrees) ||
        !read_bool("security", "pin_enabled", settings.pin_enabled) ||
        !read_bool("onboarding", "first_run_ack", settings.first_run_ack)) {
        return false;
    }

    if (settings.brightness_percent < model::kBrightnessMinPercent ||
        settings.brightness_percent > model::kBrightnessMaxPercent) {
        error = "display.brightness must be between 10 and 100";
        return false;
    }
    if (!model::is_supported_screen_timeout(settings.screen_timeout_seconds)) {
        error = "display.screen_timeout is not a supported value";
        return false;
    }
    if (!model::is_supported_rotation(settings.rotation_degrees)) {
        error = "display.rotation must be 0, 90, 180 or 270";
        return false;
    }

    if (const auto* language = document.find("locale", "language")) {
        const auto normalized = lowercase(trim(*language));
        if (normalized != "system" && normalized != "en" && normalized != "ja" && normalized != "zh_cn" &&
            normalized != "zh-cn" && normalized != "zh") {
            error = "invalid value for locale.language";
            return false;
        }
        settings.language = model::language_from_id(normalized);
    }

    if (const auto* salt = document.find("security", "pin_salt")) {
        settings.pin_salt = *salt;
    }
    if (const auto* hash = document.find("security", "pin_hash")) {
        settings.pin_hash = *hash;
    }
    if (const auto* export_dest = document.find("loot", "export_dest")) {
        settings.export_dest = *export_dest;
    }

    return true;
}

bool save_settings(const std::string& path, const model::Settings& settings, std::string& error) {
    error.clear();
    IniDocument document;
    std::string load_error;
    if (!document.load(path, load_error)) {
        // A missing or unreadable file is fine: start a fresh document.
        document = IniDocument{};
    }

    document.set("display", "colour_mode", settings.dark_mode() ? "dark" : "light");
    document.set("display", "accent", accent_text(settings.accent_theme));
    document.set("display", "brightness", std::to_string(settings.brightness_percent));
    document.set("display", "screen_timeout", std::to_string(settings.screen_timeout_seconds));
    document.set("display", "rotation", std::to_string(settings.rotation_degrees));
    document.set("locale", "language", model::language_id(settings.language));
    document.set("security", "pin_enabled", bool_text(settings.pin_enabled));
    document.set("security", "pin_salt", settings.pin_salt);
    document.set("security", "pin_hash", settings.pin_hash);
    document.set("onboarding", "first_run_ack", bool_text(settings.first_run_ack));
    document.set("loot", "export_dest", settings.export_dest);

    return document.save(path, error);
}

} // namespace app
