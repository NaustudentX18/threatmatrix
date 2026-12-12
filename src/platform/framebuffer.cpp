/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "framebuffer.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace platform {
namespace {

std::string lowercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return value;
}

bool contains(const std::string& haystack, const char* needle) {
    return haystack.find(needle) != std::string::npos;
}

bool looks_like_panel(const std::string& name) {
    if (contains(name, "hdmi")) {
        return false;
    }
    return contains(name, "mipi") || contains(name, "panel") || contains(name, "lcd");
}

} // namespace

std::string select_panel_framebuffer(const std::string& proc_fb_contents) {
    std::istringstream stream(proc_fb_contents);
    std::string line;
    while (std::getline(stream, line)) {
        std::istringstream fields(line);
        std::string index;
        std::string name;
        if (!(fields >> index) || !(fields >> name)) {
            continue;
        }
        if (index.empty() || !std::all_of(index.begin(), index.end(), [](unsigned char character) {
                return std::isdigit(character) != 0;
            })) {
            continue;
        }
        if (looks_like_panel(lowercase(name))) {
            return "/dev/fb" + index;
        }
    }
    return {};
}

std::string detect_framebuffer_device(const std::string& fallback) {
    if (const char* configured = std::getenv("LV_LINUX_FBDEV_DEVICE")) {
        if (configured[0] != '\0') {
            return configured;
        }
    }

    std::ifstream proc_fb("/proc/fb");
    if (proc_fb) {
        std::ostringstream contents;
        contents << proc_fb.rdbuf();
        const std::string panel = select_panel_framebuffer(contents.str());
        if (!panel.empty()) {
            return panel;
        }
    }

    return fallback;
}

} // namespace platform
