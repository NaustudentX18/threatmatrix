/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "executable.h"
#include "gps_parse.h"
#include "sha256.h"
#include "injection_test.h"
#include "feed_source.h"
#include "spectrum_pipeline.h"
#include "test_support.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace {

// Captured from `iw dev wlan0 link` on FogoPuter, 2026-12-15.
const char* kConnectedLink = R"(Connected to a4:99:a8:69:1b:c6 (on wlan0)
	SSID: Dustys-NBN
	freq: 2462.0
	RX: 353841 bytes (1626 packets)
	TX: 82620 bytes (568 packets)
	signal: -32 dBm
	rx bitrate: 65.0 MBit/s
	tx bitrate: 72.2 MBit/s
)";

} // namespace

TEST(iw_link_connected_parses_signal_and_ssid) {
    const auto reading = model::parse_iw_link(kConnectedLink, "wlan0");
    CHECK(reading.has_value());
    CHECK(reading->connected);
    CHECK_EQ(reading->signal_dbm, static_cast<int32_t>(-32));
    CHECK_EQ(reading->ssid, std::string("Dustys-NBN"));
    CHECK_EQ(reading->interface_name, std::string("wlan0"));
}

TEST(iw_link_disconnected_is_an_honest_down_state) {
    const auto reading = model::parse_iw_link("Not connected.\n", "wlan0");
    CHECK(reading.has_value());
    CHECK(!reading->connected);
    CHECK(reading->ssid.empty());
}

TEST(iw_link_connected_without_signal_is_not_claimed) {
    const auto reading = model::parse_iw_link("Connected to aa:bb:cc:dd:ee:ff (on wlan0)\n\tSSID: x\n");
    CHECK(reading.has_value());
    CHECK(!reading->connected);
}

TEST(iw_link_empty_output_is_no_observation) {
    CHECK(!model::parse_iw_link("").has_value());
    CHECK(!model::parse_iw_link("   \n\t\n").has_value());
}

TEST(synthetic_feed_is_deterministic_and_bounded) {
    model::SyntheticFeed first(128, 42);
    model::SyntheticFeed second(128, 42);
    std::vector<float> a;
    std::vector<float> b;
    CHECK(first.read_samples(a));
    CHECK(second.read_samples(b));
    CHECK_EQ(a.size(), static_cast<std::size_t>(128));
    CHECK_EQ(b.size(), a.size());
    for (std::size_t i = 0; i < a.size(); ++i) {
        CHECK(std::isfinite(a[i]));
        CHECK(std::fabs(a[i] - b[i]) < 1e-7f);
    }
    CHECK_EQ(std::string(first.name()), std::string("synthetic"));
    CHECK(first.synthetic());
}

TEST(synthetic_feed_frames_evolve) {
    model::SyntheticFeed feed(64, 7);
    std::vector<float> a;
    std::vector<float> b;
    CHECK(feed.read_samples(a));
    CHECK(feed.read_samples(b));
    bool different = false;
    for (std::size_t i = 0; i < a.size(); ++i) {
        different = different || std::fabs(a[i] - b[i]) > 1e-6f;
    }
    CHECK(different);
}

TEST(iw_link_feed_ingests_and_clears) {
    model::IwLinkFeed feed("wlan0");
    CHECK(!feed.synthetic());
    std::vector<float> samples;
    CHECK(!feed.read_samples(samples));

    model::RssiReading reading;
    CHECK(!feed.read_rssi(reading));

    feed.ingest(kConnectedLink);
    CHECK(feed.has_reading());
    CHECK(feed.read_rssi(reading));
    CHECK_EQ(reading.signal_dbm, static_cast<int32_t>(-32));
    CHECK_EQ(reading.interface_name, std::string("wlan0"));

    feed.ingest("Not connected.\n");
    CHECK(!feed.read_rssi(reading));
}

TEST(spectrum_pipeline_finds_a_tone_at_its_bin) {
    constexpr std::size_t kFrame = 128;
    model::SpectrumPipeline pipeline(kFrame);
    std::vector<float> samples(kFrame);
    constexpr float kBin = 20.0f;
    for (std::size_t i = 0; i < kFrame; ++i) {
        samples[i] = std::sin(2.0f * 3.14159265358979323846f * kBin * static_cast<float>(i) /
                              static_cast<float>(kFrame));
    }
    const std::vector<float>& bins = pipeline.process(samples);
    CHECK_EQ(bins.size(), kFrame / 2 + 1);
    for (float value : bins) {
        CHECK(std::isfinite(value));
        CHECK(value >= 0.0f && value <= 1.0f);
    }
    std::size_t peak = 0;
    for (std::size_t i = 1; i < bins.size(); ++i) {
        if (bins[i] > bins[peak]) {
            peak = i;
        }
    }
    CHECK(peak >= 19 && peak <= 21);
}

TEST(spectrum_pipeline_ignores_wrong_frame_size) {
    model::SpectrumPipeline pipeline(64);
    std::vector<float> wrong(32, 1.0f);
    const std::vector<float>& out = pipeline.process(wrong);
    CHECK_EQ(out.size(), static_cast<std::size_t>(33));
    for (float value : out) {
        CHECK(value == 0.0f);
    }
}

TEST(find_executable_resolves_explicit_and_path_names) {
    CHECK_EQ(platform::find_executable("/bin/sh"), std::string("/bin/sh"));
    CHECK(!platform::find_executable("sh").empty());
    CHECK(platform::find_executable("definitely-not-a-real-binary-xyz").empty());
}

TEST(aireplay_injection_output_parser) {
    CHECK(model::parse_aireplay_injection_ok("Injection is working!"));
    CHECK(!model::parse_aireplay_injection_ok("Injection is NOT working!"));
    CHECK(!model::parse_aireplay_injection_ok("Injection is NOT working! Injection is working!"));
    CHECK(!model::parse_aireplay_injection_ok(""));
    CHECK(!model::parse_aireplay_injection_ok("no result"));
}

TEST(gpsd_tpv_parser) {
    const char* output =
        "{\"class\":\"VERSION\",\"release\":\"3.25\"}\n"
        "{\"class\":\"TPV\",\"device\":\"/dev/ttyS0\",\"mode\":1}\n"
        "{\"class\":\"TPV\",\"device\":\"/dev/ttyS0\",\"mode\":2,\"lat\":-33.8688,\"lon\":151.2093,\"alt\":12.5}\n";
    const model::GpsFix fix = model::parse_gpsd_output(output);
    CHECK(fix.valid);
    CHECK(std::fabs(fix.lat - (-33.8688)) < 1e-6);
    CHECK(std::fabs(fix.lon - 151.2093) < 1e-6);
    CHECK(std::fabs(fix.alt - 12.5) < 1e-6);
    CHECK(!model::parse_gpsd_output("{\"class\":\"TPV\",\"mode\":1}\n").valid);
    CHECK(!model::parse_gpsd_output("").valid);
}

TEST(sha256_known_vector) {
    CHECK_EQ(model::sha256_hex("abc"),
             std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    CHECK_EQ(model::sha256_hex(""),
             std::string("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
}
