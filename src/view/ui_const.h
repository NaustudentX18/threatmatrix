/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>

namespace view {

// Phosphor icon glyphs used by the shell chrome.
constexpr const char* ICON_SIGN_OUT = "\uE42A";
constexpr const char* ICON_TEXT_BOLD = "\uE5BE";
constexpr const char* ICON_MOON = "\uE330";
constexpr const char* ICON_SUN = "\uE472";
constexpr const char* ICON_SQUARE_ARROW_LEFT = "\uE074";
constexpr const char* ICON_SQUARE_ARROW_RIGHT = "\uE076";
constexpr const char* ICON_MINUS = "\uE32A";
constexpr const char* ICON_PLUS = "\uE3D4";
constexpr const char* ICON_INFO = "\uE2CE";
constexpr const char* ICON_WIFI_NONE = "\uE4F0";
constexpr const char* ICON_WIFI_LOW = "\uE4EC";
constexpr const char* ICON_WIFI_MEDIUM = "\uE4EE";
constexpr const char* ICON_WIFI_HIGH = "\uE4EA";
constexpr const char* ICON_ETHERNET = "\uEDDE";
constexpr const char* ICON_BAT_FULL = "\uE7C4";
constexpr const char* ICON_BAT_HIGH = "\uE7C2";
constexpr const char* ICON_BAT_MEDIUM = "\uE7C0";
constexpr const char* ICON_BAT_LOW = "\uE7BE";
constexpr const char* ICON_BAT_EMPTY = "\uE7C6";
constexpr const char* ICON_BAT_CHARGING = "\uE0BC";

// Per-module catalog glyphs (P1). Rendered by the bundled Phosphor-Fill.ttf
// at 16 px; the catalog stores the codepoint, ui_const maps it to a string.
// Every glyph is a real Phosphor fill-weight codepoint (PUA E000-E8FF range).
constexpr const char* ICON_WIFI_SLASH = "\uE4F2";
constexpr const char* ICON_BLUETOOTH = "\uE0DA";
constexpr const char* ICON_POWER = "\uE3DA";
constexpr const char* ICON_BOLT = "\uE2DE";
constexpr const char* ICON_LIGHTNING = "\uE2DE";
constexpr const char* ICON_KEY = "\uE2D6";
constexpr const char* ICON_HANDSHAKE = "\uE582";
constexpr const char* ICON_RADAR = "\uE1D6";
constexpr const char* ICON_PACKET = "\uE466";
constexpr const char* ICON_SHIELD = "\uE40A";
constexpr const char* ICON_MAP_PIN = "\uE316";
constexpr const char* ICON_INFO_CIRCLE = "\uE2CE";
constexpr const char* ICON_EYE = "\uE220";
constexpr const char* ICON_EYE_SLASH = "\uE224";
constexpr const char* ICON_DOOR = "\uE7E6";
constexpr const char* ICON_BROADCAST = "\uE0F2";
constexpr const char* ICON_LIST = "\uE2F0";
constexpr const char* ICON_NET = "\uEDDE";
constexpr const char* ICON_MAP = "\uE31A";
constexpr const char* ICON_TABLE = "\uE476";
constexpr const char* ICON_PING = "\uE0A4";
constexpr const char* ICON_GLOBE = "\uE288";
constexpr const char* ICON_BROWSER = "\uE0F4";
constexpr const char* ICON_FILE_TEXT = "\uE23A";
constexpr const char* ICON_PLUG = "\uE946";
constexpr const char* ICON_LINK = "\uE2E2";
constexpr const char* ICON_ACTIVITY = "\uE000";
constexpr const char* ICON_WAVE = "\uE802";
constexpr const char* ICON_IR = "\uE0F2";
constexpr const char* ICON_SERIAL = "\uEB5A";
constexpr const char* ICON_CHIP = "\uE610";
constexpr const char* ICON_CPU = "\uE610";
constexpr const char* ICON_USB = "\uE956";
constexpr const char* ICON_DISK = "\uE2A0";
constexpr const char* ICON_SERVER = "\uE1DE";
constexpr const char* ICON_TOOLBOX = "\uECA0";
constexpr const char* ICON_DOWNLOAD = "\uE20C";
constexpr const char* ICON_GPS = "\uEDD8";
constexpr const char* ICON_LOCK = "\uE2FA";
constexpr const char* ICON_LOCK_OPEN = "\uE306";
constexpr const char* ICON_TRASH = "\uE4A8";
constexpr const char* ICON_ARROW_CLOCKWISE = "\uE036";
constexpr const char* ICON_SETTINGS = "\uE272";
constexpr const char* ICON_TERMINAL = "\uE47E";
constexpr const char* ICON_WARNING = "\uE4E0";
constexpr const char* ICON_SEARCH = "\uE30C";
constexpr const char* ICON_CHART_BAR = "\uE150";
constexpr const char* ICON_CHART_LINE = "\uE154";

namespace color {

// Brand accents, taken from assets/logo/mark.svg. Use these for fills,
// traces and focus rings; body text uses the text tokens below.
constexpr uint32_t kAccentPink = 0xe74670;
constexpr uint32_t kAccentOrange = 0xf2825a;
constexpr uint32_t kAccentTeal = 0x5abba7;
constexpr uint32_t kAccentBlue = 0x3c79b8;
constexpr uint32_t kAccentViolet = 0x9b7bff;
constexpr uint32_t kAccentEmerald = 0x35d69b;
constexpr uint32_t kAccentAmber = 0xffb454;
constexpr uint32_t kAccentCyan = 0x44d6e8;
constexpr uint32_t kBrandBase = 0x130133;

// Text and surface tokens are chosen so body text meets WCAG AA (4.5:1)
// against the surface it sits on. The accent values above are for non-text
// UI, where the 3:1 requirement applies.
namespace light {
constexpr uint32_t kPrimary = 0xc2255c;
constexpr uint32_t kInfo = 0x2a5f94;
constexpr uint32_t kSuccess = 0x1f7f6f;
constexpr uint32_t kWarning = 0xa8501c;
constexpr uint32_t kError = 0xc22a3e;
constexpr uint32_t kBody = 0xf7f3ff;
constexpr uint32_t kCard = 0xffffff;
constexpr uint32_t kAction = 0xefe8ff;
constexpr uint32_t kButton = 0xf1eaff;
constexpr uint32_t kBorder = 0xd3c6f2;
constexpr uint32_t kTextPrimary = 0x1b0b3a;
constexpr uint32_t kTextDisabled = 0x968bb5;
} // namespace light

namespace dark {
constexpr uint32_t kPrimary = 0xe74670;
constexpr uint32_t kInfo = 0x7fb2e5;
constexpr uint32_t kSuccess = 0x5abba7;
constexpr uint32_t kWarning = 0xf2825a;
constexpr uint32_t kError = 0xff6b81;
constexpr uint32_t kBody = 0x130133;
constexpr uint32_t kCard = 0x1b0a3f;
constexpr uint32_t kAction = 0x0d0126;
constexpr uint32_t kButton = 0x241048;
constexpr uint32_t kBorder = 0x3d2270;
constexpr uint32_t kTextPrimary = 0xf4eeff;
constexpr uint32_t kTextDisabled = 0x8f84b8;
} // namespace dark

} // namespace color

} // namespace view
