/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "application_config.h"
#include "ble_advert.h"
#include "ble_scan.h"
#include "eapol_quality.h"
#include "loot.h"
#include "sha256.h"
#include "test_support.h"
#include "wardrive_format.h"
#include "wifi_scan.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include <sys/stat.h>

namespace {

std::string temp_dir(const char* name) {
    const std::string path = (std::filesystem::temp_directory_path() / name).string();
    std::error_code error;
    std::filesystem::create_directories(path, error);
    return path;
}

std::string read_file(const std::string& path) {
    std::ifstream input(path);
    return std::string((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
}

} // namespace

TEST(ble_advert_parses_name_flags_and_tx_power) {
    // AD: flags=06, complete local name "TestBeacon", tx power -4 (0xfc).
    const std::string hex = "02 01 06  0b 09 54 65 73 74 42 65 61 63 6f 6e  02 0a fc";
    const model::BleAdvertInfo info = model::parse_ble_advert_hex(hex);
    CHECK(info.valid);
    CHECK_EQ(info.local_name, std::string("TestBeacon"));
    CHECK(info.has_tx_power);
    CHECK_EQ(info.tx_power, -4);
}

TEST(ble_advert_recognises_ibeacon_and_airtag) {
    // iBeacon: Apple 0x004C, type 0x02 len 0x15, uuid, major 1, minor 2, tx 12.
    const std::string ibeacon =
        "1a ff 4c 00 02 15 e2 c5 6d b5 df fb 48 d2 b0 60 d0 f5 a7 10 96 e0 00 01 00 02 0c";
    const model::BleAdvertInfo beacon = model::parse_ble_advert_hex(ibeacon);
    CHECK(beacon.valid);
    CHECK_EQ(beacon.beacon_type, std::string("iBeacon"));
    CHECK(beacon.detail.find("major 1") != std::string::npos);
    CHECK(beacon.detail.find("minor 2") != std::string::npos);
    CHECK(!beacon.tracker);

    // Apple FindMy/AirTag offline finding: type 0x12.
    const std::string airtag = "05 ff 4c 00 12 19";
    const model::BleAdvertInfo tag = model::parse_ble_advert_hex(airtag);
    CHECK(tag.valid);
    CHECK_EQ(tag.beacon_type, std::string("AirTag/FindMy"));
    CHECK(tag.tracker);
}

TEST(ble_advert_recognises_eddystone_fastpair_swiftpair) {
    const model::BleAdvertInfo url = model::parse_ble_advert_hex("06 16 aa fe 10 00 01");
    CHECK(url.valid);
    CHECK_EQ(url.beacon_type, std::string("Eddystone-URL"));
    CHECK(url.detail.find("http://www.a") != std::string::npos);

    const model::BleAdvertInfo fastpair = model::parse_ble_advert_hex("06 16 2c fe 12 34 56");
    CHECK(fastpair.valid);
    CHECK_EQ(fastpair.beacon_type, std::string("Fast Pair"));
    CHECK(fastpair.detail.find("0x123456") != std::string::npos);

    const model::BleAdvertInfo swift = model::parse_ble_advert_hex("06 ff 06 00 03 03 01");
    CHECK(swift.valid);
    CHECK_EQ(swift.beacon_type, std::string("Swift Pair"));
}

TEST(ble_tm_ble_helper_line_decodes_tracker) {
    const std::string output =
        "TM_BLE {\"address\":\"DC:1E:94:CC:F7:3E\",\"name\":\"DC-1E-94-CC-F7-3E\",\"rssi\":-51,"
        "\"address_type\":\"LE "
        "Random\",\"adv_hex\":\"120944432d31452d39342d43432d46372d334507ff4c0012020003\"}\n";
    const std::vector<model::BleDevice> devices = model::parse_ble_scan(output);
    CHECK_EQ(devices.size(), 1u);
    if (devices.size() == 1) {
        CHECK_EQ(devices[0].address, std::string("DC:1E:94:CC:F7:3E"));
        CHECK_EQ(devices[0].rssi, -51);
        CHECK_EQ(devices[0].address_type, std::string("LE Random"));
        CHECK_EQ(devices[0].beacon_type, std::string("AirTag/FindMy"));
        CHECK(devices[0].tracker);
        CHECK(!devices[0].advert_hex.empty());
    }
}

TEST(ble_advert_rejects_malformed_hex) {
    CHECK(!model::parse_ble_advert_hex("").valid);
    CHECK(!model::parse_ble_advert_hex("zz").valid);
    CHECK(!model::parse_ble_advert_hex("05 09 41 42").valid);
}

TEST(eapol_quality_grades_captures) {
    const model::EapolQuality full = model::assess_eapol_quality("1\n2\n3\n4\n");
    CHECK_EQ(full.grade, std::string("full"));
    CHECK_EQ(full.m1, 1);
    CHECK_EQ(full.m4, 1);

    const model::EapolQuality partial = model::assess_eapol_quality("2\n3\n");
    CHECK_EQ(partial.grade, std::string("partial"));

    const model::EapolQuality weak = model::assess_eapol_quality("1\n");
    CHECK_EQ(weak.grade, std::string("weak"));

    const model::EapolQuality none = model::assess_eapol_quality("");
    CHECK_EQ(none.grade, std::string("none"));

    const model::EapolQuality pmkid = model::assess_eapol_quality("PMKID\n");
    CHECK_EQ(pmkid.grade, std::string("pmkid"));
    CHECK(pmkid.has_pmkid);
}

TEST(evil_twin_detector_flags_open_clone_of_secured_ssid) {
    std::vector<model::ApInfo> aps = {
        {"aa:bb:cc:dd:ee:01", "Home", 2462, 11, -40, "WPA2", false},
        {"aa:bb:cc:dd:ee:02", "Home", 2462, 11, -55, "Open", false},
        {"aa:bb:cc:dd:ee:03", "Cafe", 2412, 1, -60, "Open", false},
    };
    const auto findings = model::detect_evil_twins(aps);
    CHECK_EQ(findings.size(), 1u);
    if (!findings.empty()) {
        CHECK_EQ(findings[0].ssid, std::string("Home"));
        CHECK_EQ(findings[0].suspicious_bssid, std::string("aa:bb:cc:dd:ee:02"));
        CHECK_EQ(findings[0].secured_bssid, std::string("aa:bb:cc:dd:ee:01"));
    }

    aps.pop_back();
    aps.push_back({"aa:bb:cc:dd:ee:04", "Home", 2462, 11, -50, "WPA3", false});
    CHECK_EQ(model::detect_evil_twins(aps).size(), 1u);
    aps.erase(aps.begin() + 1);
    CHECK_EQ(model::detect_evil_twins(aps).size(), 0u);
}

TEST(loot_writes_manifest_and_export_checksums) {
    const std::string loot = temp_dir("tm-loot-manifest-test");
    const std::string dest = temp_dir("tm-loot-export-test");
    setenv("THREATMATRIX_LOOT", loot.c_str(), 1);

    const std::string path = platform::new_loot_path("wifi", "scan", ".csv");
    CHECK(!path.empty());
    CHECK(platform::write_loot_text(path, "a,b\n1,2\n"));

    const std::string manifest = read_file((std::filesystem::path(loot) / "manifest.jsonl").string());
    const std::string digest = model::sha256_hex("a,b\n1,2\n");
    CHECK(manifest.find("wifi/scan_") != std::string::npos);
    CHECK(manifest.find(digest) != std::string::npos);
    CHECK_EQ(model::sha256_file_hex(path), digest);

    const std::string target = platform::export_loot(dest);
    CHECK(!target.empty());
    const std::string sums = read_file((std::filesystem::path(target) / "SHA256SUMS").string());
    CHECK(sums.find(digest) != std::string::npos);

    unsetenv("THREATMATRIX_LOOT");
    std::error_code error;
    std::filesystem::remove_all(loot, error);
    std::filesystem::remove_all(dest, error);
}

TEST(wardrive_wigle_and_gpx_require_fix_and_escape) {
    const std::vector<model::ApInfo> aps = {
        {"aa:bb:cc:dd:ee:ff", "Cafe & \"Bar\"", 2437, 6, -55, "WPA2", false},
    };
    model::GpsFix no_fix;
    CHECK(model::format_wigle_csv(aps, no_fix, "2026-12-21T21:00:00").empty());
    CHECK(model::format_gpx(aps, no_fix, "2026-12-21T21:00:00").empty());

    model::GpsFix fix;
    fix.valid = true;
    fix.lat = -33.8688;
    fix.lon = 151.2093;
    fix.alt = 12.5;
    const std::string wigle = model::format_wigle_csv(aps, fix, "2026-12-21T21:00:00");
    CHECK(wigle.find("WigleWifi-1.4") == 0);
    CHECK(wigle.find("\"aa:bb:cc:dd:ee:ff\",\"Cafe & \"\"Bar\"\"\"") != std::string::npos);
    CHECK(wigle.find("-33.868800,151.209300") != std::string::npos);

    const std::string gpx = model::format_gpx(aps, fix, "2026-12-21T21:00:00");
    CHECK(gpx.find("<gpx version=\"1.1\"") != std::string::npos);
    CHECK(gpx.find("lat=\"-33.868800\" lon=\"151.209300\"") != std::string::npos);
    CHECK(gpx.find("Cafe &amp; &quot;Bar&quot;") != std::string::npos);
}

TEST(settings_save_is_private_and_atomic) {
    const std::string dir = temp_dir("tm-settings-atomic-test");
    const std::string path = (std::filesystem::path(dir) / "threatmatrix.conf").string();
    model::Settings settings;
    settings.pin_enabled = true;
    settings.pin_salt = "salt";
    settings.pin_hash = "hash";
    std::string error;
    CHECK(app::save_settings(path, settings, error));
    struct stat st{};
    CHECK(stat(path.c_str(), &st) == 0);
    if (stat(path.c_str(), &st) == 0) {
        CHECK((st.st_mode & 0777) == 0600);
    }
    model::Settings loaded;
    CHECK(app::load_settings(path, loaded, error));
    CHECK(loaded.pin_enabled);
    std::error_code remove_error;
    std::filesystem::remove_all(dir, remove_error);
}
