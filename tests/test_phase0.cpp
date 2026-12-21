/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "capabilities.h"
#include "hardware_probe.h"
#include "job_state.h"
#include "network.h"
#include "test_support.h"
#include "wifi_packet.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {

std::string make_temp_dir(const char* pattern) {
    std::string path = std::filesystem::temp_directory_path() / pattern;
    std::error_code error;
    std::filesystem::create_directories(path, error);
    return path;
}

void write_text(const std::filesystem::path& path, const std::string& text) {
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    std::ofstream output(path, std::ios::trunc);
    output << text;
}

} // namespace

TEST(phy_name_parsing_and_validation) {
    CHECK_EQ(platform::parse_phy_name("../../../phy1"), std::string("phy1"));
    CHECK_EQ(platform::parse_phy_name("/sys/devices/platform/phy12"), std::string("phy12"));
    CHECK_EQ(platform::parse_phy_name("phy0"), std::string("phy0"));
    CHECK_EQ(platform::parse_phy_name("wlan1"), std::string(""));
    CHECK_EQ(platform::parse_phy_name("phy;rm -rf /"), std::string(""));
    CHECK(platform::is_valid_phy_name("phy1"));
    CHECK(!platform::is_valid_phy_name("phy"));
    CHECK(!platform::is_valid_phy_name("phy1x"));
    CHECK(!platform::is_valid_phy_name("wlan0"));
}

TEST(injection_marker_is_bound_to_interface_phy_and_mac) {
    const std::string marker =
        platform::format_injection_marker("wlan1", "wlan1mon", "phy1", "aa:bb:cc:dd:ee:ff");
    CHECK(platform::injection_marker_matches(marker, "wlan1", "phy1", "aa:bb:cc:dd:ee:ff"));
    CHECK(!platform::injection_marker_matches(marker, "wlan2", "phy1", "aa:bb:cc:dd:ee:ff"));
    CHECK(!platform::injection_marker_matches(marker, "wlan1", "phy2", "aa:bb:cc:dd:ee:ff"));
    CHECK(!platform::injection_marker_matches(marker, "wlan1", "phy1", "11:22:33:44:55:66"));
    // A legacy plain-text marker cannot grant injection on its own.
    CHECK(!platform::injection_marker_matches("wlan1 wlan1mon", "wlan1", "phy1", "aa:bb:cc:dd:ee:ff"));
    CHECK(!platform::injection_marker_matches("", "wlan1", "phy1", "aa:bb:cc:dd:ee:ff"));
}

TEST(serial_port_discovery_lists_only_uart_nodes) {
    const std::string root = make_temp_dir("tm-serial-test");
    write_text(std::filesystem::path(root) / "ttyS0", "");
    write_text(std::filesystem::path(root) / "ttyUSB0", "");
    write_text(std::filesystem::path(root) / "ttyACM1", "");
    write_text(std::filesystem::path(root) / "null", "");
    write_text(std::filesystem::path(root) / "tty0", "");
    const auto ports = platform::list_serial_ports(root);
    CHECK_EQ(ports.size(), 3u);
    if (ports.size() == 3) {
        CHECK_EQ(ports[0], (std::filesystem::path(root) / "ttyACM1").string());
        CHECK_EQ(ports[1], (std::filesystem::path(root) / "ttyS0").string());
        CHECK_EQ(ports[2], (std::filesystem::path(root) / "ttyUSB0").string());
    }
    std::error_code error;
    std::filesystem::remove_all(root, error);
}

TEST(hardware_token_search_finds_sysfs_metadata) {
    const std::string root = make_temp_dir("tm-hw-probe-test");
    write_text(std::filesystem::path(root) / "spi0.0" / "modalias", "spi:nrf24l01\n");
    write_text(std::filesystem::path(root) / "i2c-1" / "name", "tca8418c\n");
    const std::string matched = platform::find_hardware_token({root}, {"cc1101", "nrf24"});
    CHECK(matched.find("spi0.0") != std::string::npos);
    CHECK(platform::find_hardware_token({root}, {"cc1101", "pn532"}).empty());
    std::error_code error;
    std::filesystem::remove_all(root, error);
}

TEST(proc_stat_starttime_parser_handles_comm_with_parens) {
    const std::string line =
        "1234 (foo (bar) baz) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 12345678 99\n";
    CHECK_EQ(platform::parse_proc_stat_starttime(line), 12345678ULL);
    CHECK_EQ(platform::parse_proc_stat_starttime(""), 0ULL);
    CHECK_EQ(platform::parse_proc_stat_starttime("garbage"), 0ULL);
}

TEST(stale_job_cleanup_kills_only_recorded_process) {
    const std::string previous_xdg = std::getenv("XDG_DATA_HOME") ? std::getenv("XDG_DATA_HOME") : "";
    const std::string dir = make_temp_dir("tm-job-test");
    setenv("XDG_DATA_HOME", dir.c_str(), 1);

    const pid_t child = fork();
    if (child == 0) {
        setsid();
        for (int i = 0; i < 300; ++i) {
            usleep(100000);
        }
        _exit(0);
    }
    CHECK(child > 0);
    if (child > 0) {
        CHECK(platform::record_job(child, "test-sleeper"));
        const auto records = platform::list_recorded_jobs();
        bool found = false;
        for (const auto& record : records) {
            if (record.pid == child) {
                found = true;
            }
        }
        CHECK(found);

        const auto killed = platform::cleanup_stale_jobs();
        bool killed_child = false;
        for (pid_t pid : killed) {
            if (pid == child) {
                killed_child = true;
            }
        }
        CHECK(killed_child);
        CHECK_EQ(::kill(child, 0), -1);
        CHECK(platform::list_recorded_jobs().empty());
        int status = 0;
        ::waitpid(child, &status, WNOHANG);
    }

    if (previous_xdg.empty()) {
        unsetenv("XDG_DATA_HOME");
    }
    else {
        setenv("XDG_DATA_HOME", previous_xdg.c_str(), 1);
    }
    std::error_code error;
    std::filesystem::remove_all(dir, error);
}

TEST(tcpdump_classifier_ignores_ssid_keywords) {
    const model::WifiTcpdumpLine beacon = model::parse_tcpdump_80211_line(
        "15:02:35.836041 11.0 Mb/s 2462 MHz 11b -32dBm signal BSSID:a4:99:a8:69:1b:c6 "
        "DA:ff:ff:ff:ff:ff:ff SA:a4:99:a8:69:1b:c6 Beacon (Public Auth Data) [1.0*] ESS CH: 11");
    CHECK(beacon.valid);
    CHECK(beacon.management);
    CHECK(!beacon.data);
    CHECK(!beacon.deauth);
    CHECK_EQ(beacon.subtype, std::string("Beacon"));
    CHECK_EQ(beacon.ssid, std::string("Public Auth Data"));

    const model::WifiTcpdumpLine probe = model::parse_tcpdump_80211_line(
        "15:00:00.000001 1.0 Mb/s 2437 MHz 11b -70dBm signal BSSID:aa:bb:cc:dd:ee:ff "
        "DA:ff:ff:ff:ff:ff:ff SA:11:22:33:44:55:66 Probe Request (Data) [1.0*]");
    CHECK(probe.management);
    CHECK(probe.probe_request);
    CHECK(!probe.data);
    CHECK_EQ(probe.subtype, std::string("Probe Request"));

    const model::WifiTcpdumpLine qos = model::parse_tcpdump_80211_line(
        "15:00:00.000003 24.0 Mb/s 2437 MHz 11g -50dBm signal BSSID:aa:bb:cc:dd:ee:ff "
        "DA:11:22:33:44:55:66 SA:de:ad:be:ef:00:01 QoS Data");
    CHECK(qos.data);
    CHECK(!qos.management);
    CHECK_EQ(qos.subtype, std::string("QoS Data"));

    const model::WifiTcpdumpLine deauth = model::parse_tcpdump_80211_line(
        "15:00:00.000002 1.0 Mb/s 2462 MHz 11b -55dBm signal BSSID:aa:bb:cc:dd:ee:ff "
        "DA:11:22:33:44:55:66 SA:aa:bb:cc:dd:ee:ff DeAuthentication (Reason: 7)");
    CHECK(deauth.deauth);
    CHECK(deauth.management);
    CHECK_EQ(deauth.subtype, std::string("DeAuth"));

    const model::WifiTcpdumpLine ack = model::parse_tcpdump_80211_line(
        "15:02:35.829584 24.0 Mb/s 2462 MHz 11g -60dBm signal RA:a4:99:a8:67:28:e6 "
        "TA:90:bf:d9:01:9f:45 ACK");
    CHECK(ack.control);
    CHECK_EQ(ack.subtype, std::string("ACK"));
    CHECK_EQ(ack.sa, std::string("90:bf:d9:01:9f:45"));
}
