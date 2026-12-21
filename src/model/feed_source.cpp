/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "feed_source.h"

#include <cmath>
#include <cstdio>
#include <sstream>

namespace model {
namespace {

constexpr float kPi = 3.14159265358979323846f;

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

// Deterministic uniform [0, 1) from the feed's LCG state.
float next_unit(uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    return static_cast<float>(state >> 8) / static_cast<float>(1u << 24);
}

} // namespace

std::optional<RssiReading> parse_iw_link(const std::string& output, const std::string& interface_name) {
    if (trim(output).empty()) {
        return std::nullopt;
    }

    RssiReading reading;
    reading.interface_name = interface_name;
    bool connected = false;
    bool saw_signal = false;

    std::istringstream stream(output);
    std::string line;
    while (std::getline(stream, line)) {
        const std::string cleaned = trim(line);
        if (cleaned.rfind("Connected to ", 0) == 0) {
            connected = true;
            continue;
        }
        if (cleaned.rfind("SSID:", 0) == 0) {
            reading.ssid = trim(cleaned.substr(5));
            continue;
        }
        if (cleaned.rfind("signal:", 0) == 0) {
            const std::string rest = trim(cleaned.substr(7));
            int dbm = 0;
            if (std::sscanf(rest.c_str(), "%d dBm", &dbm) == 1) {
                reading.signal_dbm = dbm;
                saw_signal = true;
            }
        }
    }

    reading.connected = connected && saw_signal;
    if (!reading.connected) {
        reading.signal_dbm = 0;
        reading.ssid.clear();
    }
    return reading;
}

SyntheticFeed::SyntheticFeed(std::size_t frame_size, uint32_t seed)
    : frame_size_(frame_size == 0 ? 1 : frame_size), state_(seed == 0 ? 1u : seed) {}

bool SyntheticFeed::read_samples(std::vector<float>& samples) {
    if (frame_size_ < 2) {
        samples.assign(frame_size_, 0.0f);
        return true;
    }

    // Three tone peaks that drift slowly across the bin range, plus a noise
    // floor. Frequencies are in bins of the frame so the FFT shows clear
    // spectral lines that move frame to frame.
    const float phase = static_cast<float>(frame_) * 0.08f;
    const float bins[3] = {
        16.0f + 5.0f * std::sin(phase * 0.9f),
        42.0f + 4.0f * std::cos(phase * 0.7f),
        static_cast<float>(frame_size_) * 0.34f + 7.0f * std::sin(phase * 0.5f),
    };
    const float amplitudes[3] = {0.55f, 0.38f, 0.26f};

    samples.resize(frame_size_);
    const float inv_n = 1.0f / static_cast<float>(frame_size_);
    for (std::size_t i = 0; i < frame_size_; ++i) {
        const float n = static_cast<float>(i);
        float value = 0.0f;
        for (int tone = 0; tone < 3; ++tone) {
            value += amplitudes[tone] *
                     std::sin(2.0f * kPi * bins[tone] * n * inv_n + static_cast<float>(tone) * 1.1f);
        }
        const float noise = (next_unit(state_) * 2.0f - 1.0f) * 0.06f;
        samples[i] = value + noise;
    }
    ++frame_;
    return true;
}

bool SyntheticFeed::read_rssi(RssiReading& out) {
    out.connected = true;
    out.interface_name = "synthetic";
    out.ssid = "synthetic";
    out.signal_dbm = -55 + static_cast<int32_t>(std::lround(10.0f * std::sin(static_cast<float>(frame_) * 0.2f)));
    return true;
}

IwLinkFeed::IwLinkFeed(std::string interface_name) : interface_name_(std::move(interface_name)) {}

bool IwLinkFeed::read_samples(std::vector<float>& samples) {
    samples.clear();
    return false;
}

bool IwLinkFeed::read_rssi(RssiReading& out) {
    if (!reading_.has_value() || !reading_->connected) {
        return false;
    }
    out = *reading_;
    return true;
}

void IwLinkFeed::ingest(const std::string& iw_link_output) {
    auto parsed = parse_iw_link(iw_link_output, interface_name_);
    if (!parsed.has_value()) {
        reading_.reset();
        return;
    }
    parsed->interface_name = interface_name_;
    reading_ = *parsed;
}

} // namespace model
