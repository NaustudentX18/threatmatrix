/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "airodump_parser.h"
#include "ble_scan.h"
#include "nmap_hosts.h"
#include "test_support.h"
#include "wifi_packet.h"
#include "wifi_monitor.h"
#include "wifi_scan.h"
#include "wps_attack.h"

#include <string>
#include <vector>

namespace {

// Two APs: one WPA2/WPA3 with WPS, one hidden (empty SSID) open AP.
const char* kIwScan = R"(BSS aa:bb:cc:dd:ee:ff(on wlan0)
	freq: 2462
	signal: -32.00 dBm
	capability: ESS RSSI([34, 0])
	Authentication suites: PSK
	RSN:
		Version: 1
		Group cipher: CCMP
		Pairwise cipher: CCMP
		AKM: PSK
		AKM: SAE
	Authentication suites: SAE
	SSID: Mozilla
	WPS:
		Push Button: yes
		Config Methods: 0x00

BSS 11:22:33:44:55:66(on wlan0)
	freq: 5180
	signal: -70.00 dBm
	capability: ESS
	SSID:
	WPS:
)";

const char* kAirodumpCsv = R"(BSSID, First time seen, Last time seen, channel, Speed, Privacy, Cipher, Authentication, Power, # beacons, # IV, LAN IP, ID-length, ESSID
aa:bb:cc:dd:ee:ff, 2026-12-15 10:00:00, 2026-12-15 10:01:00,   6,  54,   WPA2,  CCMP-128,  PSK,      -32,    100,   0,  192.168.4.1,   8,          Home,Net
11:22:33:44:55:66, 2026-12-15 10:00:01, 2026-12-15 10:01:01,  11, 130,   WEP,   WEP-40,     MISC,     -60,     50,   0,                  ,  11,          Café

Station MAC, First time seen, Last time seen, Power, # packets, BSSID, Probed ESSIDs
de:ad:be:ef:00:01, 2026-12-15 10:00:02, 2026-12-15 10:01:02, -50,    42, aa:bb:cc:dd:ee:ff, probe,one,two
)";

const char* kBleMixed = R"(hci0 dev_found: 11:22:33:44:55:66 type LE Public rssi -62 flags 0x0000
hci0 dev_found: aa:bb:cc:dd:ee:ff type LE Random rssi -70 flags 0x0000 name Foo Bar
hci0 dev_found: 11:22:33:44:55:66 type LE Public rssi -58 flags 0x0000 name Widget
)";

const char* kNmapOutput = R"(Starting Nmap 7.94 ( https://nmap.org ) at 2026-12-15
Nmap scan report for router.lan (192.168.4.1)
Host is up (0.0040s latency).
MAC Address: 28:6C:07:12:34:56 (Ubiquiti Networks)
Nmap scan report for 192.168.4.5
Host is up.
Nmap scan report for 192.168.4.5
Host is up.
Nmap done: 254 IP addresses (2 hosts up) scanned in 2.10 seconds
)";

} // namespace

TEST(channel_for_freq_maps_known_bands) {
    CHECK_EQ(model::channel_for_freq(2412), 1);
    CHECK_EQ(model::channel_for_freq(2437), 6);
    CHECK_EQ(model::channel_for_freq(2462), 11);
    CHECK_EQ(model::channel_for_freq(2472), 13);
    CHECK_EQ(model::channel_for_freq(2484), 14);
    CHECK_EQ(model::channel_for_freq(5180), 36);
    CHECK_EQ(model::channel_for_freq(5955), 1);
    CHECK_EQ(model::channel_for_freq(2411), 0);
    CHECK_EQ(model::channel_for_freq(2473), 0);
    CHECK_EQ(model::channel_for_freq(4900), 0);
}

TEST(iw_scan_parses_two_aps) {
    const std::vector<model::ApInfo> aps = model::parse_iw_scan(kIwScan);
    CHECK_EQ(aps.size(), 2u);
    if (aps.size() < 2) {
        return;
    }
    CHECK_EQ(aps[0].bssid, "aa:bb:cc:dd:ee:ff");
    CHECK_EQ(aps[0].freq_mhz, 2462);
    CHECK_EQ(aps[0].channel, 11);
    CHECK_EQ(aps[0].signal_dbm, -32);
    CHECK_EQ(aps[0].security, "WPA2/WPA3");
    CHECK_EQ(aps[0].wps, true);
    CHECK_EQ(aps[0].ssid, "Mozilla");

    CHECK_EQ(aps[1].bssid, "11:22:33:44:55:66");
    CHECK_EQ(aps[1].freq_mhz, 5180);
    CHECK_EQ(aps[1].channel, 36);
    CHECK_EQ(aps[1].signal_dbm, -70);
    CHECK_EQ(aps[1].security, "Open");
    CHECK_EQ(aps[1].wps, true);
    CHECK_EQ(aps[1].ssid, "");
}

TEST(iw_scan_empty_output_is_empty) {
    CHECK_EQ(model::parse_iw_scan("").size(), 0u);
    CHECK_EQ(model::parse_iw_scan("some noise\n").size(), 0u);
}

TEST(airodump_csv_parses_both_sections) {
    const model::AirodumpSnapshot snapshot = model::parse_airodump_csv(kAirodumpCsv);
    CHECK_EQ(snapshot.access_points.size(), 2u);
    CHECK_EQ(snapshot.stations.size(), 1u);
    if (snapshot.access_points.size() < 2 || snapshot.stations.size() < 1) {
        return;
    }
    const model::AirodumpAp& ap = snapshot.access_points[0];
    CHECK_EQ(ap.bssid, "aa:bb:cc:dd:ee:ff");
    CHECK_EQ(ap.channel, 6);
    CHECK_EQ(ap.privacy, "WPA2");
    CHECK_EQ(ap.cipher, "CCMP-128");
    CHECK_EQ(ap.auth, "PSK");
    CHECK_EQ(ap.power, -32);
    // Unquoted comma inside the ESSID is preserved.
    CHECK_EQ(ap.ssid, "Home,Net");

    const model::AirodumpStation& station = snapshot.stations[0];
    CHECK_EQ(station.mac, "de:ad:be:ef:00:01");
    CHECK_EQ(station.bssid, "aa:bb:cc:dd:ee:ff");
    CHECK_EQ(station.power, -50);
    CHECK_EQ(station.packets, 42);
    CHECK_EQ(station.probe, "probe,one,two");
}

TEST(airodump_csv_skips_malformed_rows) {
    const std::string csv =
        "BSSID, First time seen, Last time seen, channel, Speed, Privacy, Cipher, Authentication, "
        "Power, # beacons, # IV, LAN IP, ID-length, ESSID\n"
        "too,few,fields\n"
        ", 2026-12-15, x, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, MySsid\n"
        "aa:bb:cc:dd:ee:ff, 2026-12-15, x, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, MySsid\n";
    const model::AirodumpSnapshot snapshot = model::parse_airodump_csv(csv);
    CHECK_EQ(snapshot.access_points.size(), 1u);
    if (!snapshot.access_points.empty()) {
        CHECK_EQ(snapshot.access_points[0].ssid, "11,12,MySsid");
    }
}

TEST(ble_scan_merges_duplicates_and_sorts) {
    const std::vector<model::BleDevice> devices = model::parse_ble_scan(kBleMixed);
    CHECK_EQ(devices.size(), 2u);
    if (devices.size() < 2) {
        return;
    }
    // Sorted by address.
    CHECK_EQ(devices[0].address, "11:22:33:44:55:66");
    CHECK_EQ(devices[0].address_type, "LE Public");
    CHECK_EQ(devices[0].name, "Widget");
    CHECK_EQ(devices[0].rssi, -58); // latest non-zero rssi wins
    CHECK_EQ(devices[1].address, "aa:bb:cc:dd:ee:ff");
    CHECK_EQ(devices[1].address_type, "LE Random");
    CHECK_EQ(devices[1].name, "Foo Bar");
    CHECK_EQ(devices[1].rssi, -70);
}

TEST(ble_scan_parses_bluetoothctl_names) {
    const std::vector<model::BleDevice> devices = model::parse_ble_scan(
        "Device de:ad:be:ef:00:02 Some Name\nDevice 11:22:33:44:55:66 (public)\n");
    CHECK_EQ(devices.size(), 2u);
    if (devices.size() < 2) {
        return;
    }
    CHECK_EQ(devices[0].address, "11:22:33:44:55:66");
    CHECK_EQ(devices[0].name, ""); // "(public)" is not a name
    CHECK_EQ(devices[0].rssi, 0);
    CHECK_EQ(devices[1].address, "de:ad:be:ef:00:02");
    CHECK_EQ(devices[1].name, "Some"); // first token only; no rssi in this format
}

TEST(nmap_ping_parses_hosts_and_dedups) {
    const std::vector<model::NmapHost> hosts = model::parse_nmap_ping(kNmapOutput);
    CHECK_EQ(hosts.size(), 2u);
    if (hosts.size() < 2) {
        return;
    }
    CHECK_EQ(hosts[0].ip, "192.168.4.1");
    CHECK_EQ(hosts[0].mac, "28:6C:07:12:34:56");
    CHECK_EQ(hosts[0].vendor, "Ubiquiti Networks");
    CHECK_EQ(hosts[1].ip, "192.168.4.5");
    CHECK_EQ(hosts[1].mac, "");
    CHECK_EQ(hosts[1].vendor, "");
}

TEST(nmap_ping_ignores_non_ipv4_reports) {
    const char* output = "Nmap scan report for fe80::1%wlan0 (not-an-ip)\n"
                         "Host is up.\n"
                         "Nmap scan report for 999.1.1.1\n";
    const std::vector<model::NmapHost> hosts = model::parse_nmap_ping(output);
    CHECK_EQ(hosts.size(), 0u);
}
TEST(iw_scan_ignores_bss_load_as_access_point) {
    const char* scan = R"(BSS aa:bb:cc:dd:ee:ff(on wlan0)
	freq: 2417.0
	signal: -45.00 dBm
	capability: ESS Privacy
	RSN:	 * Version: 1
		 * Authentication suites: PSK
	BSS Load:
		 * station count: 4
	SSID: RealNet
)";
    const std::vector<model::ApInfo> aps = model::parse_iw_scan(scan);
    CHECK_EQ(aps.size(), 1u);
    if (!aps.empty()) {
        CHECK_EQ(aps[0].bssid, std::string("aa:bb:cc:dd:ee:ff"));
        CHECK_EQ(aps[0].ssid, std::string("RealNet"));
        CHECK_EQ(aps[0].signal_dbm, -45);
        CHECK_EQ(aps[0].channel, 2);
    }
}

TEST(airodump_csv_drops_empty_key_column) {
    const std::string csv =
        "BSSID, First time seen, Last time seen, channel, Speed, Privacy, Cipher, Authentication, "
        "Power, # beacons, # IV, LAN IP, ID-length, ESSID, Key\r\n"
        "10:13:31:E7:54:A1, 2026-12-15 14:13:06, 2026-12-15 14:13:23, 11, 195, WPA2, CCMP, PSK, -77, 32, 1, 0. 0. 0. 0, 13, TelstraE754A1, \r\n"
        "92:BF:D9:AA:D8:9D, 2026-12-15 14:13:06, 2026-12-15 14:13:25, 11, 65, WPA2, CCMP, PSK, -38, 68, 0, 0. 0. 0. 0, 0, , \r\n";
    const model::AirodumpSnapshot snapshot = model::parse_airodump_csv(csv);
    CHECK_EQ(snapshot.access_points.size(), 2u);
    if (snapshot.access_points.size() == 2) {
        CHECK_EQ(snapshot.access_points[0].ssid, std::string("TelstraE754A1"));
        CHECK_EQ(snapshot.access_points[1].ssid, std::string(""));
    }
}

TEST(tcpdump_wifi_line_parser) {
    const char* beacon =
        "15:02:35.836041 11.0 Mb/s 2462 MHz 11b -32dBm signal BSSID:a4:99:a8:69:1b:c6 "
        "DA:ff:ff:ff:ff:ff:ff SA:a4:99:a8:69:1b:c6 Beacon (Dustys-NBN) [1.0* 2.0*] ESS CH: 11, PRIVACY";
    const model::WifiTcpdumpLine b = model::parse_tcpdump_80211_line(beacon);
    CHECK(b.valid);
    CHECK_EQ(b.channel, 11);
    CHECK_EQ(b.rssi, -32);
    CHECK_EQ(b.sa, std::string("a4:99:a8:69:1b:c6"));
    CHECK_EQ(b.bssid, std::string("a4:99:a8:69:1b:c6"));
    CHECK(b.management);
    CHECK(!b.data);

    const char* ack = "15:02:35.829584 24.0 Mb/s 2462 MHz 11g -60dBm signal RA:a4:99:a8:67:28:e6 "
                      "TA:90:bf:d9:01:9f:45 BA";
    const model::WifiTcpdumpLine a = model::parse_tcpdump_80211_line(ack);
    CHECK(a.valid);
    CHECK_EQ(a.channel, 11);
    CHECK_EQ(a.rssi, -60);
    CHECK(a.control);

    const model::WifiTcpdumpLine probe = model::parse_tcpdump_80211_line(
        "15:00:00.000001 1.0 Mb/s 2437 MHz 11b -70dBm signal BSSID:aa:bb:cc:dd:ee:ff "
        "DA:ff:ff:ff:ff:ff:ff SA:11:22:33:44:55:66 Probe Request (HomeNet) [1.0*]");
    CHECK(probe.valid);
    CHECK(probe.probe_request);
    CHECK(probe.management);
    CHECK_EQ(probe.channel, 6);
    CHECK_EQ(probe.sa, std::string("11:22:33:44:55:66"));
    CHECK_EQ(probe.ssid, std::string("HomeNet"));

    const model::WifiTcpdumpLine deauth = model::parse_tcpdump_80211_line(
        "15:00:00.000002 1.0 Mb/s 2462 MHz 11b -55dBm signal BSSID:aa:bb:cc:dd:ee:ff "
        "DA:11:22:33:44:55:66 SA:aa:bb:cc:dd:ee:ff DeAuthentication (Reason: 7)");
    CHECK(deauth.valid);
    CHECK(deauth.deauth);
    CHECK(deauth.management);

    CHECK(!model::parse_tcpdump_80211_line("tcpdump: listening on wlan1").valid);
}


TEST(iw_phy_dual_band_channel_plan) {
    const std::string iw_info =
        "Wiphy phy1\n"
        "\tBand 1:\n"
        "\t\tFrequencies:\n"
        "\t\t\t* 2412.0 MHz [1] (16.0 dBm)\n"
        "\t\t\t* 2437.0 MHz [6] (16.0 dBm)\n"
        "\t\t\t* 2462.0 MHz [11] (16.0 dBm)\n"
        "\t\t\t* 2484.0 MHz [14] (disabled)\n"
        "\tBand 2:\n"
        "\t\tFrequencies:\n"
        "\t\t\t* 5180.0 MHz [36] (13.0 dBm)\n"
        "\t\t\t* 5260.0 MHz [52] (13.0 dBm) (radar detection)\n"
        "\t\t\t* 5600.0 MHz [120] (disabled)\n"
        "\t\t\t* 5745.0 MHz [149] (13.0 dBm)\n"
        "\tSupported commands:\n";
    const auto channels = platform::parse_iw_phy_channels(iw_info);
    CHECK_EQ(channels.size(), 6u);
    bool has_36 = false;
    bool has_14 = false;
    bool has_120 = false;
    for (const auto& hop : channels) {
        if (hop.channel == 36) {
            has_36 = true;
            CHECK_EQ(hop.frequency_mhz, 5180);
            CHECK_EQ(hop.band, '5');
        }
        if (hop.channel == 14) {
            has_14 = true;
        }
        if (hop.channel == 120) {
            has_120 = true;
        }
        if (hop.channel == 1) {
            CHECK_EQ(hop.band, '2');
        }
    }
    CHECK(has_36);
    CHECK(!has_14);
    CHECK(!has_120);
    CHECK_EQ(platform::format_channel_bands(channels), std::string("2.4+5 GHz"));
    const auto plan = platform::make_hop_plan(channels);
    CHECK_EQ(plan.size(), channels.size());
    CHECK_EQ(plan[0], 1);
    CHECK_EQ(plan[1], 36);
    CHECK_EQ(plan[2], 6);
    CHECK_EQ(plan[3], 149);
    bool has_52 = false;
    for (int channel : plan) {
        if (channel == 52) {
            has_52 = true;
        }
    }
    CHECK(has_52);
    CHECK(platform::parse_iw_phy_channels("Wiphy phy0\nBand 1:\n\tFrequencies:\n").empty());
}

TEST(wps_reaver_pin_and_psk_parse_from_separate_lines) {
    const std::string output =
        "[+] WPS transaction succeeded!\n"
        "[+] WPS PIN: '12345670'\n"
        "[+] WPS PSK: 'hunter2pass'\n";
    const model::WpsResult result = model::parse_reaver_output(output);
    CHECK(result.pin_found);
    CHECK_EQ(result.pin, std::string("12345670"));
    CHECK_EQ(result.psk, std::string("hunter2pass"));

    const model::WpsResult failed = model::parse_reaver_output("[FAILED] WPS transaction failed\n");
    CHECK(!failed.pin_found);
    CHECK(failed.pin.empty());
    CHECK(failed.psk.empty());
}
