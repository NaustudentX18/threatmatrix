/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "application_config.h"
#include "settings.h"
#include "test_support.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace {

std::string temp_path(const char* name) {
    return (std::filesystem::temp_directory_path() / name).string();
}

void write_file(const std::string& path, const std::string& contents) {
    std::ofstream output(path, std::ios::trunc);
    output << contents;
}

std::string read_file(const std::string& path) {
    std::ifstream input(path);
    return std::string((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
}

} // namespace

TEST(settings_round_trip) {
    const std::string path = temp_path("threatmatrix-test-roundtrip.conf");
    model::Settings settings;
    settings.color_mode = model::ColorMode::Light;
    settings.brightness_percent = 35;
    settings.screen_timeout_seconds = 60;
    settings.rotation_degrees = 180;
    settings.language = model::Language::Japanese;
    settings.pin_enabled = true;
    settings.pin_salt = "abc123";
    settings.pin_hash = "deadbeef";
    settings.first_run_ack = true;

    std::string error;
    CHECK(app::save_settings(path, settings, error));

    model::Settings loaded;
    CHECK(app::load_settings(path, loaded, error));
    CHECK_EQ(loaded.color_mode, model::ColorMode::Light);
    CHECK_EQ(loaded.brightness_percent, 35);
    CHECK_EQ(loaded.screen_timeout_seconds, 60);
    CHECK_EQ(loaded.rotation_degrees, 180);
    CHECK_EQ(loaded.language, model::Language::Japanese);
    CHECK(loaded.pin_enabled);
    CHECK_EQ(loaded.pin_salt, std::string("abc123"));
    CHECK_EQ(loaded.pin_hash, std::string("deadbeef"));
    CHECK(loaded.first_run_ack);

    std::filesystem::remove(path);
}

TEST(settings_preserve_comments_and_unknown_keys) {
    const std::string path = temp_path("threatmatrix-test-preserve.conf");
    write_file(path,
               "# Threat Matrix settings\n"
               "[display]\n"
               "colour_mode=light\n"
               "vendor_tweak=keep-me\n"
               "\n"
               "[custom]\n"
               "key=value\n");

    model::Settings settings;
    std::string error;
    CHECK(app::load_settings(path, settings, error));
    settings.brightness_percent = 55;
    CHECK(app::save_settings(path, settings, error));

    const std::string contents = read_file(path);
    CHECK(contents.find("# Threat Matrix settings") != std::string::npos);
    CHECK(contents.find("vendor_tweak=keep-me") != std::string::npos);
    CHECK(contents.find("key=value") != std::string::npos);
    CHECK(contents.find("brightness=55") != std::string::npos);

    model::Settings reloaded;
    CHECK(app::load_settings(path, reloaded, error));
    CHECK_EQ(reloaded.brightness_percent, 55);

    std::filesystem::remove(path);
}

TEST(settings_reject_invalid_values) {
    const std::string path = temp_path("threatmatrix-test-invalid.conf");
    std::string error;
    model::Settings settings;

    write_file(path, "[display]\nbrightness=500\n");
    CHECK(!app::load_settings(path, settings, error));
    CHECK(!error.empty());

    write_file(path, "[display]\nscreen_timeout=7\n");
    CHECK(!app::load_settings(path, settings, error));

    write_file(path, "[display]\nrotation=45\n");
    CHECK(!app::load_settings(path, settings, error));

    write_file(path, "[locale]\nlanguage=kr\n");
    CHECK(!app::load_settings(path, settings, error));

    write_file(path, "[display]\ncolour_mode=neon\n");
    CHECK(!app::load_settings(path, settings, error));

    std::filesystem::remove(path);
}

TEST(settings_read_legacy_dark_mode_key) {
    const std::string path = temp_path("threatmatrix-test-legacy.conf");
    write_file(path, "[application]\ndark_mode=no\n");

    model::Settings settings;
    std::string error;
    CHECK(app::load_settings(path, settings, error));
    CHECK_EQ(settings.color_mode, model::ColorMode::Light);

    std::filesystem::remove(path);
}

TEST(settings_missing_file_is_an_error_not_a_crash) {
    model::Settings settings;
    std::string error;
    CHECK(!app::load_settings(temp_path("threatmatrix-test-missing.conf"), settings, error));
    CHECK(!error.empty());
    // Defaults survive.
    CHECK_EQ(settings.brightness_percent, 80);
}

TEST(settings_value_predicates) {
    CHECK(model::is_supported_screen_timeout(0));
    CHECK(model::is_supported_screen_timeout(300));
    CHECK(!model::is_supported_screen_timeout(45));
    CHECK(model::is_supported_rotation(270));
    CHECK(!model::is_supported_rotation(45));
    CHECK_EQ(std::string(model::language_id(model::Language::SimplifiedChinese)), std::string("zh_CN"));
    CHECK_EQ(model::language_from_id("ja"), model::Language::Japanese);
    CHECK_EQ(model::language_from_id("nope", model::Language::English), model::Language::English);
}

TEST(cycle_supported_value_steps_wraps_and_snaps) {
    const auto& timeouts = model::supported_screen_timeouts();

    // Steps through the set and wraps at both ends.
    CHECK_EQ(model::cycle_supported_value(timeouts, 0, 1), 15);
    CHECK_EQ(model::cycle_supported_value(timeouts, 600, 1), 0);
    CHECK_EQ(model::cycle_supported_value(timeouts, 0, -1), 600);
    CHECK_EQ(model::cycle_supported_value(timeouts, 30, -1), 15);

    // A value outside the set (hand-edited config) snaps in the direction of
    // travel instead of sticking or skipping past a step.
    CHECK_EQ(model::cycle_supported_value(timeouts, 45, 1), 60);
    CHECK_EQ(model::cycle_supported_value(timeouts, 45, -1), 30);
    CHECK_EQ(model::cycle_supported_value(timeouts, 5000, 1), 0);
    CHECK_EQ(model::cycle_supported_value(timeouts, -5, -1), 600);

    // Single-value and empty sets cannot move.
    const std::vector<int32_t> single = {7};
    CHECK_EQ(model::cycle_supported_value(single, 7, 1), 7);
    CHECK_EQ(model::cycle_supported_value(single, 7, -1), 7);
    const std::vector<int32_t> none;
    CHECK_EQ(model::cycle_supported_value(none, 42, 1), 42);
}
