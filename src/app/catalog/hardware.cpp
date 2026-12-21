/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "../../view/ui_const.h"
#include "../module_catalog.h"

#include "tool_module_screen.h"

namespace model {
namespace catalog {

const std::vector<ModuleDescriptor>& hardware() {
    static const std::vector<ModuleDescriptor> rows = {
        {"ir-info", "IR devices", "ir-ctl features for TX/RX lirc devices.",
         platform::Capability::Filesystem, false, false,
         {"/bin/sh", "-c", "for d in /dev/lirc*; do [ -e \"$d\" ] || continue; echo \"== $d\"; ir-ctl -d \"$d\" --features 2>&1; done"},
         &screen::create_tool_module_screen, view::ICON_IR},
        {"ir-receive", "IR receive", "Raw IR receive from /dev/lirc1 (ESC stop)",
         platform::Capability::Filesystem, false, false, {"ir-ctl", "-d", "/dev/lirc1", "-r"},
         &screen::create_tool_module_screen, view::ICON_IR},
        {"serial-list", "Serial ports", "List serial devices",
         platform::Capability::Filesystem, false, false,
         {"/bin/sh", "-c", "ls -l /dev/ttyS* /dev/ttyAMA* /dev/ttyUSB* /dev/ttyACM* 2>/dev/null || echo 'no serial ports'"},
         &screen::create_tool_module_screen, view::ICON_SERIAL},
        {"serial-115200", "Serial 115200", "Raw serial monitor (ESC stop)",
         platform::Capability::Filesystem, false, false,
         {"/bin/sh", "-c", "stty -F /dev/ttyS0 115200 raw -echo 2>/dev/null; echo 'monitoring /dev/ttyS0 @115200 (ESC stop)'; cat /dev/ttyS0"},
         &screen::create_tool_module_screen, view::ICON_SERIAL},
        {"serial-9600", "Serial 9600", "Raw serial monitor (ESC stop)",
         platform::Capability::Filesystem, false, false,
         {"/bin/sh", "-c", "stty -F /dev/ttyS0 9600 raw -echo 2>/dev/null; echo 'monitoring /dev/ttyS0 @9600 (ESC stop)'; cat /dev/ttyS0"},
         &screen::create_tool_module_screen, view::ICON_SERIAL},
        {"i2c-list", "I2C buses", "i2cdetect -l", platform::Capability::Filesystem, false, true,
         {"i2cdetect", "-l"}, &screen::create_tool_module_screen, view::ICON_CHIP},
        {"i2c-scan", "I2C scan", "i2cdetect -y 1", platform::Capability::Filesystem, false, true,
         {"i2cdetect", "-y", "1"}, &screen::create_tool_module_screen, view::ICON_CHIP},
        {"spi-list", "SPI devices", "Show spidev and SPI bus devices", platform::Capability::Filesystem,
         false, false,
         {"/bin/sh", "-c", "ls -l /dev/spidev* 2>/dev/null; echo '---'; ls /sys/bus/spi/devices 2>/dev/null"},
         &screen::create_tool_module_screen, view::ICON_CHIP},
        {"gpio-chips", "GPIO chips", "gpiodetect", platform::Capability::Filesystem, false, true,
         {"gpiodetect"}, &screen::create_tool_module_screen, view::ICON_CPU},
        {"gpio-info", "GPIO chip0", "gpioinfo gpiochip0", platform::Capability::Filesystem, false,
         true, {"gpioinfo", "gpiochip0"}, &screen::create_tool_module_screen, view::ICON_CPU},
        {"usb-list", "USB devices", "lsusb", platform::Capability::Filesystem, false, false, {"lsusb"},
         &screen::create_tool_module_screen, view::ICON_USB},
        {"storage", "Disk usage", "df -h", platform::Capability::Filesystem, false, false, {"df", "-h"},
         &screen::create_tool_module_screen, view::ICON_DISK},
        {"http-loot", "Serve loot :8080", "python3 http.server on the loot directory (ESC stop)",
         platform::Capability::Filesystem, false, false,
         {"/bin/sh", "-c", "D=\"$HOME/.local/share/threatmatrix/loot\"; mkdir -p \"$D\"; cd \"$D\" || exit 1; IP=$(hostname -I 2>/dev/null | awk '{print $1}'); echo \"Serving $D at http://$IP:8080 (ESC stop)\"; python3 -m http.server 8080"},
         &screen::create_tool_module_screen, view::ICON_SERVER},
    };
    return rows;
}

} // namespace catalog
} // namespace model
