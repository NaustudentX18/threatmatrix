/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace platform {

// Root directory for captures, scans and exported evidence. Honors
// $THREATMATRIX_LOOT; otherwise <data root>/loot.
std::string loot_root();

// Creates (if needed) and returns a directory under the loot root for a
// category ("wifi", "ble", "network", "ir", ...). Empty on failure.
std::string ensure_loot_dir(const std::string& category);

// Unique path prefix (no extension) under the category, stamped with local
// time and PID, e.g. .../wifi/wifi_scan_20261215_140102_1234. Returns empty
// when the directory cannot be created.
std::string new_loot_prefix(const std::string& category, const std::string& name);

// Convenience: prefix + extension, e.g. new_loot_prefix("wifi","scan") + ".csv".
std::string new_loot_path(const std::string& category, const std::string& name, const std::string& extension);

// Writes a file with 0600 permissions, creating parent directories. Returns
// false and sets `error` (when non-null) on failure.
bool write_loot_text(const std::string& path, const std::string& content, std::string* error = nullptr);

// Copies the whole loot tree to an export destination for off-device review
// (the PC over the network share, or any writable directory). The
// destination is `dest`; the loot tree is copied under it as `threatmatrix-loot`.
// Returns the destination directory on success, empty on failure.
std::string export_loot(const std::string& dest);

struct LootFile {
    std::string path;
    std::string relative;
    std::uintmax_t bytes{0};
};

// Sorted regular files under the loot root.
std::vector<LootFile> list_loot_files();

// Deletes/renames a file inside the loot root. Paths outside the root and
// protected metadata files (manifest.jsonl, timeline.jsonl, engagement.json)
// are rejected. Both log a timeline event.
bool delete_loot_file(const std::string& path, std::string* error = nullptr);
bool rename_loot_file(const std::string& path, const std::string& new_name, std::string* error = nullptr);

} // namespace platform
