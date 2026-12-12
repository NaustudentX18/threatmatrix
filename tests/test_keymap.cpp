/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "linux_input.h"
#include "test_support.h"

#if defined(__linux__)
#include <linux/input.h>

TEST(keymap_navigation_keys) {
    CHECK_EQ(platform::map_key_code(KEY_ESC, false), static_cast<uint32_t>(LV_KEY_ESC));
    CHECK_EQ(platform::map_key_code(KEY_ENTER, false), static_cast<uint32_t>(LV_KEY_ENTER));
    CHECK_EQ(platform::map_key_code(KEY_KPENTER, false), static_cast<uint32_t>(LV_KEY_ENTER));
    CHECK_EQ(platform::map_key_code(KEY_UP, false), static_cast<uint32_t>(LV_KEY_UP));
    CHECK_EQ(platform::map_key_code(KEY_DOWN, false), static_cast<uint32_t>(LV_KEY_DOWN));
    CHECK_EQ(platform::map_key_code(KEY_LEFT, false), static_cast<uint32_t>(LV_KEY_LEFT));
    CHECK_EQ(platform::map_key_code(KEY_RIGHT, false), static_cast<uint32_t>(LV_KEY_RIGHT));
    CHECK_EQ(platform::map_key_code(KEY_BACKSPACE, false), static_cast<uint32_t>(LV_KEY_BACKSPACE));
    CHECK_EQ(platform::map_key_code(KEY_PAGEUP, false), static_cast<uint32_t>(LV_KEY_PREV));
    CHECK_EQ(platform::map_key_code(KEY_PAGEDOWN, false), static_cast<uint32_t>(LV_KEY_NEXT));
}

TEST(keymap_bare_letters_act_as_arrows_outside_text_entry) {
    CHECK_EQ(platform::map_key_code(KEY_F, false), static_cast<uint32_t>(LV_KEY_UP));
    CHECK_EQ(platform::map_key_code(KEY_X, false), static_cast<uint32_t>(LV_KEY_DOWN));
    CHECK_EQ(platform::map_key_code(KEY_Z, false), static_cast<uint32_t>(LV_KEY_LEFT));
    CHECK_EQ(platform::map_key_code(KEY_C, false), static_cast<uint32_t>(LV_KEY_RIGHT));
}

TEST(keymap_bare_letters_are_text_inside_text_entry) {
    CHECK_EQ(platform::map_key_code(KEY_F, true), static_cast<uint32_t>('f'));
    CHECK_EQ(platform::map_key_code(KEY_X, true), static_cast<uint32_t>('x'));
    CHECK_EQ(platform::map_key_code(KEY_Z, true), static_cast<uint32_t>('z'));
    CHECK_EQ(platform::map_key_code(KEY_C, true), static_cast<uint32_t>('c'));
}

TEST(keymap_digits_and_symbols) {
    CHECK_EQ(platform::map_key_code(KEY_0, false), static_cast<uint32_t>('0'));
    CHECK_EQ(platform::map_key_code(KEY_9, false), static_cast<uint32_t>('9'));
    CHECK_EQ(platform::map_key_code(KEY_KP5, false), static_cast<uint32_t>('5'));
    CHECK_EQ(platform::map_key_code(KEY_DOT, false), static_cast<uint32_t>('.'));
    CHECK_EQ(platform::map_key_code(KEY_SPACE, false), static_cast<uint32_t>(' '));
}

TEST(keymap_special_keys) {
    CHECK_EQ(platform::map_key_code(KEY_SYSRQ, false), platform::kKeyPrintScreen);
    CHECK_EQ(platform::map_key_code(KEY_HELP, false), platform::kKeyHelp);
}

TEST(keymap_unknown_code_is_zero) {
    CHECK_EQ(platform::map_key_code(KEY_F12, false), static_cast<uint32_t>(0));
    CHECK_EQ(platform::map_key_code(KEY_CAPSLOCK, true), static_cast<uint32_t>(0));
}

TEST(key_names_are_readable) {
    CHECK_EQ(std::string(platform::describe_key(LV_KEY_ESC)), std::string("Esc"));
    CHECK_EQ(std::string(platform::describe_key(LV_KEY_ENTER)), std::string("Enter"));
    CHECK_EQ(std::string(platform::describe_key('a')), std::string("a"));
}

#endif // __linux__
