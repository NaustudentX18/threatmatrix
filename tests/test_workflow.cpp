/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "engagement.h"
#include "loot.h"
#include "payload_manifest.h"
#include "report_format.h"
#include "test_support.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace {

std::string make_loot_dir(const char* name) {
    const std::string path = (std::filesystem::temp_directory_path() / name).string();
    std::error_code error;
    std::filesystem::remove_all(path, error);
    std::filesystem::create_directories(path, error);
    return path;
}

} // namespace

TEST(report_formatters_include_engagement_and_hash) {
    model::ReportEngagement engagement;
    engagement.name = "Acme <HQ>";
    engagement.operator_name = "Forest";
    engagement.scope = "192.168.4.0/24";
    engagement.authorization_note = "Signed SOW #1";
    engagement.created_at = "2026-12-21T00:00:00Z";
    const std::vector<model::ReportFile> files = {{"wifi/scan.csv", 42, "abc123"}};

    const std::string md = model::format_report_markdown(engagement, files, "2026-12-21T01:00:00Z");
    CHECK(md.find("Acme <HQ>") != std::string::npos);
    CHECK(md.find("Signed SOW #1") != std::string::npos);
    CHECK(md.find("| wifi/scan.csv | 42 | `abc123` |") != std::string::npos);

    const std::string html = model::format_report_html(engagement, files, "2026-12-21T01:00:00Z");
    CHECK(html.find("Acme &lt;HQ&gt;") != std::string::npos);
    CHECK(html.find("abc123") != std::string::npos);

    const std::string json = model::format_report_json(engagement, files, "2026-12-21T01:00:00Z");
    CHECK(json.find("\"scope\": \"192.168.4.0/24\"") != std::string::npos);
    CHECK(json.find("\"sha256\": \"abc123\"") != std::string::npos);
}

TEST(engagement_round_trip_and_timeline) {
    const std::string dir = make_loot_dir("tm-engagement-test");
    setenv("THREATMATRIX_LOOT", dir.c_str(), 1);
    model::ReportEngagement engagement;
    engagement.name = "Test \"Engagement\"";
    engagement.operator_name = "op";
    engagement.scope = "lab";
    engagement.authorization_note = "note";
    std::string error;
    CHECK(platform::save_engagement(engagement, &error));
    const model::ReportEngagement loaded = platform::load_engagement();
    CHECK_EQ(loaded.name, std::string("Test \"Engagement\""));
    CHECK_EQ(loaded.operator_name, std::string("op"));
    CHECK_EQ(loaded.scope, std::string("lab"));
    CHECK_EQ(loaded.authorization_note, std::string("note"));
    CHECK(!loaded.created_at.empty());
    platform::append_timeline("test_event", "detail");
    std::ifstream timeline(std::filesystem::path(dir) / "timeline.jsonl");
    std::string line;
    std::getline(timeline, line);
    CHECK(line.find("test_event") != std::string::npos);
    unsetenv("THREATMATRIX_LOOT");
    std::error_code remove_error;
    std::filesystem::remove_all(dir, remove_error);
}

TEST(loot_list_delete_rename_respects_root_and_protected_metadata) {
    const std::string dir = make_loot_dir("tm-loot-manager-test");
    setenv("THREATMATRIX_LOOT", dir.c_str(), 1);
    const std::string path = platform::new_loot_path("wifi", "scan", ".csv");
    CHECK(platform::write_loot_text(path, "a,b\n1,2\n"));
    const auto files = platform::list_loot_files();
    CHECK(files.size() >= 2u); // file + manifest entry
    std::string error;
    CHECK(!platform::delete_loot_file((std::filesystem::path(dir) / "manifest.jsonl").string(), &error));
    CHECK(!platform::rename_loot_file(
        (std::filesystem::path(dir) / "manifest.jsonl").string(), "x.jsonl", &error));
    CHECK(!platform::delete_loot_file("/etc/passwd", &error));

    CHECK(platform::rename_loot_file(path, "renamed.csv", &error));
    CHECK(std::filesystem::exists(std::filesystem::path(dir) / "wifi" / "renamed.csv"));
    CHECK(!std::filesystem::exists(path));
    CHECK(platform::delete_loot_file((std::filesystem::path(dir) / "wifi" / "renamed.csv").string(), &error));
    CHECK(!std::filesystem::exists(std::filesystem::path(dir) / "wifi" / "renamed.csv"));
    CHECK(!platform::rename_loot_file(
        (std::filesystem::path(dir) / "manifest.jsonl").string(), "bad/name", &error));

    unsetenv("THREATMATRIX_LOOT");
    std::error_code remove_error;
    std::filesystem::remove_all(dir, remove_error);
}

TEST(payload_manifest_parse_format_and_argv) {
    model::PayloadManifest manifest;
    manifest.description = "Scan target";
    manifest.needs_root = true;
    manifest.schedule_seconds = 300;
    manifest.enabled = true;
    manifest.args.push_back({"target", "Target host", "127.0.0.1", true});
    manifest.args.push_back({"port", "Port", "80", false});
    const std::string text = model::format_payload_manifest(manifest);
    const model::PayloadManifest parsed = model::parse_payload_manifest(text);
    CHECK(parsed.valid);
    CHECK_EQ(parsed.description, std::string("Scan target"));
    CHECK(parsed.needs_root);
    CHECK_EQ(parsed.schedule_seconds, 300);
    CHECK(parsed.enabled);
    CHECK_EQ(parsed.args.size(), 2u);
    if (parsed.args.size() == 2) {
        CHECK_EQ(parsed.args[0].name, std::string("target"));
        CHECK(parsed.args[0].required);
        CHECK_EQ(parsed.args[1].default_value, std::string("80"));
    }
    std::vector<std::string> argv;
    std::string error;
    std::map<std::string, std::string> values{{"target", "192.168.4.1"}};
    CHECK(model::build_payload_argv("/tmp/payload.sh", parsed, values, &argv, &error));
    CHECK_EQ(argv.size(), 3u);
    if (argv.size() == 3) {
        CHECK_EQ(argv[1], std::string("192.168.4.1"));
        CHECK_EQ(argv[2], std::string("80"));
    }
    values["target"] = "";
    // default 127.0.0.1 satisfies required target too
    CHECK(model::build_payload_argv("/tmp/payload.sh", parsed, values, &argv, &error));
    CHECK(!model::payload_is_due(0, 0, 100));
    CHECK(model::payload_is_due(60, 0, 100));
    CHECK(!model::payload_is_due(60, 50, 100));
    CHECK(model::payload_is_due(60, 40, 100));
}
