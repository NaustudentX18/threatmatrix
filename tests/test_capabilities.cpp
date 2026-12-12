/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "capabilities.h"
#include "test_support.h"

#include <string>

namespace {

const char* kIwList = R"(Wiphy phy0
	Band 1:
		Capabilities: 0x1062
	Supported interface modes:
		 * IBSS
		 * managed
		 * AP
		 * AP/VLAN
		 * monitor
		 * mesh point
	Band 2:
		Capabilities: 0x1062
)";

} // namespace

TEST(iw_list_reports_monitor_and_ap) {
    const auto capabilities = platform::parse_iw_list(kIwList);
    CHECK(capabilities.monitor);
    CHECK(capabilities.ap);
}

TEST(iw_list_without_modes_block) {
    const auto capabilities = platform::parse_iw_list("Wiphy phy0\n\tBand 1:\n");
    CHECK(!capabilities.monitor);
    CHECK(!capabilities.ap);
}

TEST(iw_list_managed_only) {
    const auto capabilities =
        platform::parse_iw_list("Supported interface modes:\n\t * managed\n\nBand 1:\n");
    CHECK(!capabilities.monitor);
    CHECK(!capabilities.ap);
}

TEST(iw_list_empty_output) {
    const auto capabilities = platform::parse_iw_list("");
    CHECK(!capabilities.monitor);
    CHECK(!capabilities.ap);
}

TEST(bluez_version_parsing) {
    CHECK_EQ(platform::parse_bluez_version("bluetoothctl: 5.66\n"), std::string("5.66"));
    CHECK_EQ(platform::parse_bluez_version("no version here"), std::string(""));
}

TEST(bluez_version_comparison) {
    CHECK(platform::version_at_least("5.66", 5, 55));
    CHECK(platform::version_at_least("5.55", 5, 55));
    CHECK(!platform::version_at_least("5.54", 5, 55));
    CHECK(platform::version_at_least("6.0", 5, 55));
    CHECK(!platform::version_at_least("4.9", 5, 55));
    CHECK(!platform::version_at_least("garbage", 5, 55));
}

TEST(capability_metadata_is_complete) {
    for (std::size_t index = 0; index < platform::kCapabilityCount; ++index) {
        const auto capability = static_cast<platform::Capability>(index);
        CHECK(std::string(platform::capability_id(capability)) != "unknown");
        CHECK(std::string(platform::capability_label(capability)) != "Unknown capability");
        CHECK(std::string(platform::capability_requirement(capability)) != "unknown hardware");
    }
}

TEST(injection_is_never_claimed) {
    const auto status = platform::probe_capability(platform::Capability::WifiInject);
    CHECK(!status.available);
    CHECK(!status.detail.empty());
}
