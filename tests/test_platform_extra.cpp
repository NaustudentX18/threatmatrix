/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "loot.h"
#include "network.h"
#include "wifi_monitor.h"
#include "test_support.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include <sys/stat.h>
#include <unistd.h>

TEST(interface_name_validation_rejects_shell_characters) {
    CHECK(platform::is_valid_interface_name("wlan0"));
    CHECK(platform::is_valid_interface_name("wlan1mon"));
    CHECK(platform::is_valid_interface_name("enp0s3.10"));
    CHECK(!platform::is_valid_interface_name(""));
    CHECK(!platform::is_valid_interface_name("wlan0;rm -rf /"));
    CHECK(!platform::is_valid_interface_name("wlan0 mon"));
    CHECK(!platform::is_valid_interface_name("$(id)"));
}

TEST(loopback_ipv4_cidr_is_a_network) {
    CHECK_EQ(platform::local_ipv4_cidr("lo"), std::string("127.0.0.0/8"));
}

TEST(loot_helpers_create_private_files_under_custom_root) {
    char template_path[] = "/tmp/tm-loot-test-XXXXXX";
    const char* root = mkdtemp(template_path);
    CHECK(root != nullptr);
    if (!root) {
        return;
    }
    setenv("THREATMATRIX_LOOT", root, 1);

    CHECK_EQ(platform::loot_root(), std::string(root));
    const std::string dir = platform::ensure_loot_dir("wifi");
    CHECK(!dir.empty());
    CHECK(std::filesystem::is_directory(dir));

    const std::string path = platform::new_loot_path("wifi", "scan", ".csv");
    CHECK(path.rfind(dir, 0) == 0);
    CHECK(path.size() > 4 && path.substr(path.size() - 4) == ".csv");

    CHECK(platform::write_loot_text(path, "a,b\n1,2\n"));
    std::ifstream file(path);
    std::string content;
    std::getline(file, content);
    CHECK_EQ(content, std::string("a,b"));

    struct stat st{};
    CHECK(stat(path.c_str(), &st) == 0);
    if (stat(path.c_str(), &st) == 0) {
        CHECK((st.st_mode & 0777) == 0600);
    }

    unsetenv("THREATMATRIX_LOOT");
    std::error_code ec;
    std::filesystem::remove_all(root, ec);
}

TEST(monitor_start_script_rejects_bad_interface_names) {
    CHECK(platform::monitor_start_script("wlan1; rm -rf /").empty());
    CHECK(platform::monitor_start_script("wlan1").find("airmon-ng start wlan1") != std::string::npos);
}

TEST(monitor_start_script_bounds_iw_and_airmon_with_timeout) {
    // A wedged rtl8821au driver holds the nl80211 mutex and blocks forever;
    // every iw/airmon-ng call the app makes must carry a timeout(1) guard so
    // the app's UI thread cannot hang (the 2026-12-21 device wedge).
    const std::string script = platform::monitor_start_script("wlan1");
    CHECK(script.find("timeout 10 airmon-ng start wlan1") != std::string::npos);
    CHECK(script.find("timeout 5 ip link set wlan1mon up") != std::string::npos);
}
