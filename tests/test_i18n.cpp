/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "i18n.h"
#include "test_support.h"

#include <cstdlib>
#include <string>

TEST(i18n_translates_known_strings_and_passes_unknown) {
    app::i18n::reset_for_tests();
    CHECK_EQ(app::i18n::tr("Settings"), std::string("Settings"));
    CHECK_EQ(app::i18n::tr("No such string"), std::string("No such string"));

    app::i18n::set_language(model::Language::Japanese);
    CHECK_EQ(app::i18n::active_language(), model::Language::Japanese);
    CHECK_EQ(app::i18n::tr("Settings"), std::string("設定"));
    CHECK_EQ(app::i18n::tr("Language"), std::string("言語"));
    CHECK_EQ(app::i18n::tr("NOT AVAILABLE"), std::string("利用不可"));
    CHECK_EQ(app::i18n::tr("No such string"), std::string("No such string"));

    app::i18n::set_language(model::Language::SimplifiedChinese);
    CHECK_EQ(app::i18n::tr("Settings"), std::string("设置"));
    CHECK_EQ(app::i18n::tr("Network"), std::string("网络"));
    CHECK_EQ(app::i18n::tr("WiFi Guardian"), std::string("WiFi 守护者"));
    app::i18n::reset_for_tests();
}

TEST(i18n_language_cycle_and_labels) {
    app::i18n::reset_for_tests();
    CHECK_EQ(app::i18n::cycle_language(model::Language::System, 1), model::Language::English);
    CHECK_EQ(app::i18n::cycle_language(model::Language::SimplifiedChinese, 1), model::Language::System);
    CHECK_EQ(app::i18n::cycle_language(model::Language::System, -1), model::Language::SimplifiedChinese);
    CHECK_EQ(app::i18n::language_label(model::Language::English), std::string("English"));
    CHECK_EQ(app::i18n::language_label(model::Language::Japanese), std::string("日本語"));
    CHECK_EQ(app::i18n::language_label(model::Language::SimplifiedChinese), std::string("简体中文"));
    CHECK_EQ(app::i18n::language_label(model::Language::System), std::string("System language"));
}

TEST(i18n_resolves_system_locale) {
    setenv("LC_ALL", "ja_JP.UTF-8", 1);
    CHECK_EQ(app::i18n::resolve_language(model::Language::System), model::Language::Japanese);
    setenv("LC_ALL", "zh_CN.UTF-8", 1);
    CHECK_EQ(app::i18n::resolve_language(model::Language::System), model::Language::SimplifiedChinese);
    setenv("LC_ALL", "en_US.UTF-8", 1);
    CHECK_EQ(app::i18n::resolve_language(model::Language::System), model::Language::English);
    unsetenv("LC_ALL");
    app::i18n::reset_for_tests();
}
