/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "loot.h"

#include "engagement.h"
#include "paths.h"
#include "../model/sha256.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <vector>

#include <sys/stat.h>
#include <unistd.h>

namespace platform {
namespace {

std::string padded(int value, int width) {
    char buffer[16]{};
    std::snprintf(buffer, sizeof(buffer), "%0*d", width, value);
    return buffer;
}

std::string utc_timestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm utc{};
    gmtime_r(&now, &utc);
    char buffer[32]{};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &utc);
    return buffer;
}

std::string json_escape(const std::string& value) {
    std::string out;
    for (char ch : value) {
        if (ch == '"') {
            out += "\\\"";
        }
        else if (ch == '\\') {
            out += "\\\\";
        }
        else if (ch == '\n' || ch == '\r') {
            out += ' ';
        }
        else {
            out += ch;
        }
    }
    return out;
}

// Appends one chain-of-custody entry to <loot root>/manifest.jsonl. Every
// write_loot_text() call lands here, so each evidence file has a timestamp,
// byte size and SHA-256 without a resident database.
void append_manifest_entry(const std::string& path, const std::string& content) {
    std::error_code error;
    const std::filesystem::path root(loot_root());
    const std::filesystem::path relative = std::filesystem::relative(path, root, error);
    if (error || relative.empty()) {
        return;
    }
    const std::string rel = relative.generic_string();
    if (rel.rfind("..", 0) == 0 || rel == "manifest.jsonl") {
        return;
    }
    std::filesystem::create_directories(root, error);
    const std::filesystem::path manifest = root / "manifest.jsonl";
    std::ofstream output(manifest, std::ios::binary | std::ios::app);
    if (!output) {
        return;
    }
    output << "{\"ts\":\"" << utc_timestamp() << "\",\"path\":\"" << json_escape(rel)
           << "\",\"bytes\":" << content.size() << ",\"sha256\":\"" << model::sha256_hex(content) << "\"}\n";
    output.close();
    ::chmod(manifest.c_str(), 0600);
}

} // namespace

std::string loot_root() {
    if (const char* env = std::getenv("THREATMATRIX_LOOT"); env != nullptr && env[0] != '\0') {
        return env;
    }
    return (std::filesystem::path(data_root()) / "loot").string();
}

std::string ensure_loot_dir(const std::string& category) {
    std::error_code error;
    const std::filesystem::path dir =
        category.empty() ? std::filesystem::path(loot_root()) : std::filesystem::path(loot_root()) / category;
    std::filesystem::create_directories(dir, error);
    if (error || !std::filesystem::is_directory(dir, error)) {
        return {};
    }
    ::chmod(dir.c_str(), 0700);
    return dir.string();
}

std::string new_loot_prefix(const std::string& category, const std::string& name) {
    const std::string dir = ensure_loot_dir(category);
    if (dir.empty()) {
        return {};
    }
    const auto now = std::chrono::system_clock::now();
    const std::time_t timestamp = std::chrono::system_clock::to_time_t(now);
    const auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
    std::tm local{};
    localtime_r(&timestamp, &local);
    const std::string stamp = std::to_string(local.tm_year + 1900) + padded(local.tm_mon + 1, 2) +
                              padded(local.tm_mday, 2) + "_" + padded(local.tm_hour, 2) +
                              padded(local.tm_min, 2) + padded(local.tm_sec, 2) + "_" +
                              padded(static_cast<int>(millis.count()), 3);
    return dir + "/" + name + "_" + stamp + "_" + std::to_string(static_cast<int>(::getpid()));
}

std::string
new_loot_path(const std::string& category, const std::string& name, const std::string& extension) {
    const std::string prefix = new_loot_prefix(category, name);
    return prefix.empty() ? std::string() : prefix + extension;
}

std::string export_loot(const std::string& dest) {
    if (dest.empty()) {
        return {};
    }
    const std::string source = loot_root();
    std::error_code error;
    if (!std::filesystem::is_directory(source, error)) {
        return {};
    }
    // Mirror the loot tree under <dest>/threatmatrix-loot. copy_options
    // overwrite_existing so a repeated export refreshes the copy.
    const std::filesystem::path target = std::filesystem::path(dest) / "threatmatrix-loot";
    std::error_code copy_error;
    std::filesystem::copy(source,
                          target,
                          std::filesystem::copy_options::recursive |
                              std::filesystem::copy_options::overwrite_existing,
                          copy_error);
    if (copy_error || !std::filesystem::is_directory(target, copy_error)) {
        return {};
    }

    // Chain-of-custody digest for the exported copy. Streamed so a large
    // capture does not have to fit in RAM.
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(target, copy_error)) {
        if (copy_error) {
            break;
        }
        if (!entry.is_regular_file(copy_error)) {
            continue;
        }
        if (entry.path().filename() == "SHA256SUMS") {
            continue;
        }
        files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());
    std::ofstream sums(target / "SHA256SUMS", std::ios::binary | std::ios::trunc);
    if (sums) {
        for (const auto& file : files) {
            const std::string digest = model::sha256_file_hex(file.string());
            if (digest.empty()) {
                continue;
            }
            sums << digest << "  " << std::filesystem::relative(file, target, copy_error).generic_string()
                 << "\n";
        }
        sums.close();
        ::chmod((target / "SHA256SUMS").c_str(), 0600);
    }
    return target.string();
}

bool write_loot_text(const std::string& path, const std::string& content, std::string* error) {
    if (path.empty()) {
        if (error) {
            *error = "empty path";
        }
        return false;
    }
    std::error_code ec;
    const std::filesystem::path target(path);
    if (!target.parent_path().empty()) {
        std::filesystem::create_directories(target.parent_path(), ec);
    }
    const std::string temp = path + ".tmp." + std::to_string(static_cast<long long>(::getpid()));
    {
        std::ofstream stream(temp, std::ios::binary | std::ios::trunc);
        if (!stream) {
            if (error) {
                *error = "cannot open " + path;
            }
            return false;
        }
        stream.write(content.data(), static_cast<std::streamsize>(content.size()));
        stream.close();
        if (!stream) {
            if (error) {
                *error = "write failed " + path;
            }
            std::filesystem::remove(temp, ec);
            return false;
        }
    }
    ::chmod(temp.c_str(), 0600);
    std::filesystem::rename(temp, target, ec);
    if (ec) {
        if (error) {
            *error = "write failed " + path + ": " + ec.message();
        }
        std::filesystem::remove(temp, ec);
        return false;
    }
    ::chmod(path.c_str(), 0600);
    append_manifest_entry(path, content);
    return true;
}

std::vector<LootFile> list_loot_files() {
    std::vector<LootFile> files;
    std::error_code error;
    const std::filesystem::path root(loot_root());
    if (!std::filesystem::is_directory(root, error)) {
        return files;
    }
    for (const auto& entry : std::filesystem::recursive_directory_iterator(root, error)) {
        if (error) {
            break;
        }
        std::error_code inner;
        if (!entry.is_regular_file(inner)) {
            continue;
        }
        LootFile file;
        file.path = entry.path().string();
        file.relative = std::filesystem::relative(entry.path(), root, inner).generic_string();
        file.bytes = entry.file_size(inner);
        files.push_back(std::move(file));
    }
    std::sort(files.begin(), files.end(), [](const LootFile& a, const LootFile& b) {
        return a.relative < b.relative;
    });
    return files;
}

namespace {

bool protected_metadata_name(const std::string& name) {
    return name == "manifest.jsonl" || name == "timeline.jsonl" || name == "engagement.json" ||
           name.rfind(".threatmatrix", 0) == 0;
}

bool resolve_loot_file(const std::string& path, std::filesystem::path* out, std::string* error) {
    std::error_code ec;
    const std::filesystem::path root = std::filesystem::weakly_canonical(loot_root(), ec);
    if (ec || !std::filesystem::is_directory(root, ec)) {
        if (error) {
            *error = "loot root missing";
        }
        return false;
    }
    const std::filesystem::path target = std::filesystem::weakly_canonical(path, ec);
    if (ec || !std::filesystem::is_regular_file(target, ec)) {
        if (error) {
            *error = "file not found";
        }
        return false;
    }
    if (target != root && root != target.parent_path() &&
        target.string().rfind(root.string() + "/", 0) != 0) {
        if (error) {
            *error = "path outside loot root";
        }
        return false;
    }
    if (protected_metadata_name(target.filename().string())) {
        if (error) {
            *error = "protected loot metadata";
        }
        return false;
    }
    *out = target;
    return true;
}

} // namespace

bool delete_loot_file(const std::string& path, std::string* error) {
    std::filesystem::path target;
    if (!resolve_loot_file(path, &target, error)) {
        return false;
    }
    std::error_code ec;
    const std::string relative =
        std::filesystem::relative(target, std::filesystem::path(loot_root()), ec).generic_string();
    if (!std::filesystem::remove(target, ec) || ec) {
        if (error) {
            *error = ec ? ec.message() : "delete failed";
        }
        return false;
    }
    append_timeline("loot_deleted", relative);
    return true;
}

bool rename_loot_file(const std::string& path, const std::string& new_name, std::string* error) {
    if (new_name.empty() || new_name == "." || new_name == ".." || new_name.find('/') != std::string::npos ||
        new_name.find('\\') != std::string::npos || new_name.find('\0') != std::string::npos) {
        if (error) {
            *error = "invalid file name";
        }
        return false;
    }
    std::filesystem::path target;
    if (!resolve_loot_file(path, &target, error)) {
        return false;
    }
    if (protected_metadata_name(new_name)) {
        if (error) {
            *error = "protected loot metadata name";
        }
        return false;
    }
    const std::filesystem::path destination = target.parent_path() / new_name;
    std::error_code ec;
    if (std::filesystem::exists(destination, ec)) {
        if (error) {
            *error = "destination already exists";
        }
        return false;
    }
    const std::string relative =
        std::filesystem::relative(target, std::filesystem::path(loot_root()), ec).generic_string();
    std::filesystem::rename(target, destination, ec);
    if (ec) {
        if (error) {
            *error = ec.message();
        }
        return false;
    }
    append_timeline("loot_renamed", relative + " -> " + new_name);
    return true;
}

} // namespace platform
