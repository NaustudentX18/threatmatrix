/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "dsp.h"

#include <algorithm>
#include <cmath>

namespace model {
namespace {

constexpr float kPi = 3.14159265358979323846f;

bool is_power_of_two(std::size_t n) {
    return n >= 2 && (n & (n - 1)) == 0;
}

float clamp01(float t) {
    return std::min(1.0f, std::max(0.0f, t));
}

} // namespace

std::vector<float> hann_window(std::size_t n) {
    if (n < 2) {
        return std::vector<float>(std::max<std::size_t>(n, 1), 1.0f);
    }
    std::vector<float> window(n);
    const float span = static_cast<float>(n - 1);
    for (std::size_t i = 0; i < n; ++i) {
        const float phase = 2.0f * kPi * static_cast<float>(i) / span;
        window[i] = 0.5f * (1.0f - std::cos(phase));
    }
    return window;
}

bool fft(std::vector<std::complex<float>>& samples) {
    const std::size_t n = samples.size();
    if (!is_power_of_two(n)) {
        return false;
    }

    // Bit-reversal permutation.
    for (std::size_t i = 1, j = 0; i < n; ++i) {
        std::size_t bit = n >> 1;
        for (; (j & bit) != 0; bit >>= 1) {
            j ^= bit;
        }
        j ^= bit;
        if (i < j) {
            std::swap(samples[i], samples[j]);
        }
    }

    // Butterfly stages.
    for (std::size_t len = 2; len <= n; len <<= 1) {
        const float angle = -2.0f * kPi / static_cast<float>(len);
        const std::complex<float> wlen(std::cos(angle), std::sin(angle));
        for (std::size_t i = 0; i < n; i += len) {
            std::complex<float> w(1.0f, 0.0f);
            const std::size_t half = len / 2;
            for (std::size_t k = 0; k < half; ++k) {
                const std::complex<float> u = samples[i + k];
                const std::complex<float> v = samples[i + k + half] * w;
                samples[i + k] = u + v;
                samples[i + k + half] = u - v;
                w *= wlen;
            }
        }
    }
    return true;
}

std::vector<float> real_magnitudes(const std::vector<std::complex<float>>& spectrum) {
    const std::size_t n = spectrum.size();
    if (n == 0) {
        return {};
    }
    const std::size_t bins = n / 2 + 1;
    std::vector<float> magnitudes(bins);
    for (std::size_t k = 0; k < bins; ++k) {
        magnitudes[k] = std::abs(spectrum[k]);
    }
    return magnitudes;
}

float magnitude_to_db(float magnitude, float floor_db) {
    if (magnitude <= 0.0f) {
        return floor_db;
    }
    const float db = 20.0f * std::log10(magnitude);
    return std::max(db, floor_db);
}

float iir_step(float previous, float sample, float alpha) {
    const float a = std::min(1.0f, std::max(0.0f, alpha));
    return a * sample + (1.0f - a) * previous;
}

IirSmoother::IirSmoother(std::size_t bins, float alpha)
    : state_(bins, 0.0f), alpha_(std::min(1.0f, std::max(0.0f, alpha))) {}

const std::vector<float>& IirSmoother::process(const std::vector<float>& frame) {
    if (frame.size() != state_.size()) {
        return state_;
    }
    if (!seeded_) {
        state_ = frame;
        seeded_ = true;
        return state_;
    }
    for (std::size_t i = 0; i < state_.size(); ++i) {
        state_[i] = iir_step(state_[i], frame[i], alpha_);
    }
    return state_;
}

void IirSmoother::reset() {
    std::fill(state_.begin(), state_.end(), 0.0f);
    seeded_ = false;
}

AgcNormalizer::AgcNormalizer(float floor_db, float ceiling_db, float attack, float release)
    : floor_(floor_db), ceiling_(ceiling_db), attack_(attack), release_(release) {}

std::vector<float> AgcNormalizer::process(const std::vector<float>& frame) {
    if (frame.empty()) {
        return {};
    }
    if (!manual_) {
        float observed_floor = frame[0];
        float observed_ceiling = frame[0];
        for (float value : frame) {
            observed_floor = std::min(observed_floor, value);
            observed_ceiling = std::max(observed_ceiling, value);
        }
        // Chase the observed extremes: fast on attack (rise), slow on release
        // (fall) so a brief spike does not collapse the display range.
        const float floor_coeff = observed_floor < floor_ ? attack_ : release_;
        const float ceiling_coeff = observed_ceiling > ceiling_ ? attack_ : release_;
        floor_ += floor_coeff * (observed_floor - floor_);
        ceiling_ += ceiling_coeff * (observed_ceiling - ceiling_);
    }
    const float span = ceiling_ - floor_;
    std::vector<float> normalised(frame.size());
    if (span <= 0.0f) {
        std::fill(normalised.begin(), normalised.end(), 0.0f);
        return normalised;
    }
    for (std::size_t i = 0; i < frame.size(); ++i) {
        normalised[i] = clamp01((frame[i] - floor_) / span);
    }
    return normalised;
}

void AgcNormalizer::set_manual(float floor_db, float ceiling_db) {
    floor_ = floor_db;
    ceiling_ = ceiling_db;
    manual_ = true;
}

void AgcNormalizer::set_auto() {
    manual_ = false;
}

PaletteLut::PaletteLut(std::vector<RgbColor> stops) : stops_(std::move(stops)) {}

RgbColor PaletteLut::color_at(float t) const {
    if (stops_.empty()) {
        return RgbColor{};
    }
    if (stops_.size() == 1) {
        return stops_[0];
    }
    const float clamped = clamp01(t);
    const float scaled = clamped * static_cast<float>(stops_.size() - 1);
    const std::size_t lower = static_cast<std::size_t>(scaled);
    const std::size_t upper = std::min(lower + 1, stops_.size() - 1);
    const float frac = scaled - static_cast<float>(lower);
    const RgbColor& a = stops_[lower];
    const RgbColor& b = stops_[upper];
    const auto mix = [frac](std::uint8_t x, std::uint8_t y) {
        return static_cast<std::uint8_t>(static_cast<float>(x) + frac * (static_cast<float>(y) - static_cast<float>(x)));
    };
    return RgbColor{mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b)};
}

} // namespace model