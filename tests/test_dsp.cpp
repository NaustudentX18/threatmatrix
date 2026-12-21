/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "dsp.h"
#include "ring_buffer.h"
#include "test_support.h"

#include <cmath>
#include <complex>
#include <vector>

namespace {

constexpr float kTol = 1e-4f;

bool near(float actual, float expected, float tol = kTol) {
    return std::fabs(actual - expected) <= tol;
}

#define CHECK_NEAR(...) CHECK(near(__VA_ARGS__))

} // namespace

// ---------------------------------------------------------------------------
// Hann window
// ---------------------------------------------------------------------------
TEST(hann_window_endpoints_and_symmetry) {
    const std::vector<float> w = model::hann_window(8);
    CHECK_EQ(w.size(), static_cast<std::size_t>(8));
    CHECK_NEAR(w[0], 0.0f);
    CHECK_NEAR(w[7], 0.0f);
    // Symmetric about the centre.
    for (std::size_t i = 0; i < 4; ++i) {
        CHECK_NEAR(w[i], w[7 - i]);
    }
    // Peak at the centre is 1.
    CHECK_NEAR(w[3] + w[4], 2.0f * 0.5f * (1.0f - std::cos(3.14159265358979323846f * 6.0f / 7.0f)) + 1e-6f);
}

TEST(hann_window_known_values) {
    const std::vector<float> w = model::hann_window(4);
    CHECK_EQ(w.size(), static_cast<std::size_t>(4));
    CHECK_NEAR(w[0], 0.0f);
    CHECK_NEAR(w[1], 0.75f);
    CHECK_NEAR(w[2], 0.75f);
    CHECK_NEAR(w[3], 0.0f);
}

TEST(hann_window_degenerate) {
    const std::vector<float> w1 = model::hann_window(1);
    CHECK_EQ(w1.size(), static_cast<std::size_t>(1));
    CHECK_NEAR(w1[0], 1.0f);
}

// ---------------------------------------------------------------------------
// FFT
// ---------------------------------------------------------------------------
TEST(fft_rejects_non_power_of_two) {
    std::vector<std::complex<float>> samples = {{1, 0}, {2, 0}, {3, 0}};
    CHECK(!model::fft(samples));
    // Buffer untouched.
    CHECK_NEAR(samples[0].real(), 1.0f);
    CHECK_NEAR(samples[1].real(), 2.0f);
    CHECK_NEAR(samples[2].real(), 3.0f);
}

TEST(fft_dc_input_lands_in_bin_zero) {
    std::vector<std::complex<float>> samples(8, std::complex<float>(1.0f, 0.0f));
    CHECK(model::fft(samples));
    CHECK_NEAR(std::abs(samples[0]), 8.0f, 1e-3f);
    for (std::size_t k = 1; k < 8; ++k) {
        CHECK_NEAR(std::abs(samples[k]), 0.0f, 1e-3f);
    }
}

TEST(fft_complex_exponential_peaks_at_its_bin) {
    // x[n] = exp(2*pi*j*k0*n/N) transforms to a single spike at bin k0.
    const std::size_t n = 8;
    const std::size_t k0 = 3;
    std::vector<std::complex<float>> samples(n);
    for (std::size_t i = 0; i < n; ++i) {
        const float phase = 2.0f * 3.14159265358979323846f * static_cast<float>(k0) * static_cast<float>(i) /
                            static_cast<float>(n);
        samples[i] = std::complex<float>(std::cos(phase), std::sin(phase));
    }
    CHECK(model::fft(samples));
    for (std::size_t k = 0; k < n; ++k) {
        const float expected = (k == k0) ? static_cast<float>(n) : 0.0f;
        CHECK_NEAR(std::abs(samples[k]), expected, 1e-3f);
    }
}

TEST(real_magnitudes_returns_unique_bins) {
    std::vector<std::complex<float>> spectrum(8, std::complex<float>(0.0f, 0.0f));
    spectrum[0] = {6.0f, 0.0f};
    spectrum[1] = {8.0f, 0.0f};
    const std::vector<float> mag = model::real_magnitudes(spectrum);
    CHECK_EQ(mag.size(), static_cast<std::size_t>(5)); // n/2 + 1
    CHECK_NEAR(mag[0], 6.0f);
    CHECK_NEAR(mag[1], 8.0f);
    CHECK_NEAR(mag[4], 0.0f);
}

// ---------------------------------------------------------------------------
// dB conversion
// ---------------------------------------------------------------------------
TEST(magnitude_to_db_known_values) {
    CHECK_NEAR(model::magnitude_to_db(1.0f, -100.0f), 0.0f);
    CHECK_NEAR(model::magnitude_to_db(0.1f, -100.0f), -20.0f);
    CHECK_NEAR(model::magnitude_to_db(0.01f, -100.0f), -40.0f);
}

TEST(magnitude_to_db_clamps_at_floor) {
    CHECK_NEAR(model::magnitude_to_db(0.0f, -100.0f), -100.0f);
    CHECK_NEAR(model::magnitude_to_db(-5.0f, -60.0f), -60.0f);
    CHECK_NEAR(model::magnitude_to_db(1e-20f, -100.0f), -100.0f);
    // Above the floor the true value is returned.
    CHECK_NEAR(model::magnitude_to_db(1e-3f, -100.0f), -60.0f);
}

// ---------------------------------------------------------------------------
// IIR
// ---------------------------------------------------------------------------
TEST(iir_step_alpha_one_passes_through) {
    CHECK_NEAR(model::iir_step(5.0f, 10.0f, 1.0f), 10.0f);
}

TEST(iir_step_alpha_half_midpoints) {
    CHECK_NEAR(model::iir_step(0.0f, 10.0f, 0.5f), 5.0f);
    CHECK_NEAR(model::iir_step(5.0f, 10.0f, 0.5f), 7.5f);
}

TEST(iir_smoother_seeds_then_smooths) {
    model::IirSmoother smoother(3, 0.5f);
    const std::vector<float> first = {1.0f, 2.0f, 3.0f};
    const std::vector<float>& out1 = smoother.process(first);
    CHECK_EQ(out1.size(), static_cast<std::size_t>(3));
    CHECK_NEAR(out1[0], 1.0f);
    CHECK_NEAR(out1[1], 2.0f);
    CHECK_NEAR(out1[2], 3.0f);
    // Second frame: each bin moves half way toward the new sample.
    const std::vector<float> second = {3.0f, 4.0f, 5.0f};
    const std::vector<float>& out2 = smoother.process(second);
    CHECK_NEAR(out2[0], 2.0f);
    CHECK_NEAR(out2[1], 3.0f);
    CHECK_NEAR(out2[2], 4.0f);
}

TEST(iir_smoother_reset_reseeds) {
    model::IirSmoother smoother(2, 0.5f);
    smoother.process({10.0f, 10.0f});
    smoother.reset();
    const std::vector<float>& out = smoother.process({1.0f, 2.0f});
    CHECK_NEAR(out[0], 1.0f);
    CHECK_NEAR(out[1], 2.0f);
}

TEST(iir_smoother_ignores_mismatched_frame) {
    model::IirSmoother smoother(3, 0.5f);
    const std::vector<float>& out = smoother.process({1.0f, 2.0f}); // wrong size
    CHECK_EQ(out.size(), static_cast<std::size_t>(3));
    CHECK_NEAR(out[0], 0.0f);
}

// ---------------------------------------------------------------------------
// AGC
// ---------------------------------------------------------------------------
TEST(agc_manual_normalises_fixed_range) {
    model::AgcNormalizer agc(-60.0f, 0.0f, 0.2f, 0.05f);
    agc.set_manual(-60.0f, 0.0f);
    CHECK(agc.manual());
    const std::vector<float> frame = {-60.0f, -30.0f, 0.0f};
    const std::vector<float> out = agc.process(frame);
    CHECK_NEAR(out[0], 0.0f);
    CHECK_NEAR(out[1], 0.5f);
    CHECK_NEAR(out[2], 1.0f);
}

TEST(agc_auto_ceiling_rises_floor_holds_when_release_zero) {
    model::AgcNormalizer agc(-100.0f, -100.0f, 1.0f, 0.0f);
    // attack=1: the ceiling jumps to the observed max in one frame.
    // release=0: the floor holds its initial value instead of chasing the min.
    const std::vector<float> frame = {-50.0f, -20.0f, -80.0f};
    const std::vector<float> out = agc.process(frame);
    CHECK_NEAR(agc.ceiling_db(), -20.0f);
    CHECK_NEAR(agc.floor_db(), -100.0f);
    // Range [-100, -20], span 80.
    CHECK_NEAR(out[0], 0.625f);
    CHECK_NEAR(out[1], 1.0f);
    CHECK_NEAR(out[2], 0.25f);
}

TEST(agc_auto_converges_when_attack_and_release_are_instant) {
    model::AgcNormalizer agc(-100.0f, -100.0f, 1.0f, 1.0f);
    const std::vector<float> frame = {-50.0f, -20.0f, -80.0f};
    const std::vector<float> out = agc.process(frame);
    CHECK_NEAR(agc.ceiling_db(), -20.0f);
    CHECK_NEAR(agc.floor_db(), -80.0f);
    // Range [-80, -20], span 60.
    CHECK_NEAR(out[0], 0.5f);
    CHECK_NEAR(out[1], 1.0f);
    CHECK_NEAR(out[2], 0.0f);
}

TEST(agc_degenerate_span_returns_zero) {
    model::AgcNormalizer agc(-40.0f, -40.0f, 0.5f, 0.5f);
    agc.set_manual(-40.0f, -40.0f);
    const std::vector<float> out = agc.process({-40.0f, -40.0f});
    CHECK_NEAR(out[0], 0.0f);
    CHECK_NEAR(out[1], 0.0f);
}

TEST(agc_empty_frame_is_noop) {
    model::AgcNormalizer agc(-60.0f, 0.0f, 0.2f, 0.05f);
    const std::vector<float> out = agc.process({});
    CHECK(out.empty());
}

// ---------------------------------------------------------------------------
// Palette
// ---------------------------------------------------------------------------
TEST(palette_empty_is_black) {
    model::PaletteLut lut({});
    const model::RgbColor c = lut.color_at(0.5f);
    CHECK_EQ(static_cast<int>(c.r), 0);
    CHECK_EQ(static_cast<int>(c.g), 0);
    CHECK_EQ(static_cast<int>(c.b), 0);
}

TEST(palette_single_stop_returns_it) {
    model::PaletteLut lut({model::RgbColor{10, 20, 30}});
    CHECK_EQ(static_cast<int>(lut.color_at(0.0f).r), 10);
    CHECK_EQ(static_cast<int>(lut.color_at(1.0f).b), 30);
}

TEST(palette_interpolates_between_stops) {
    model::PaletteLut lut({model::RgbColor{0, 0, 0}, model::RgbColor{100, 200, 50}});
    const model::RgbColor mid = lut.color_at(0.5f);
    CHECK_EQ(static_cast<int>(mid.r), 50);
    CHECK_EQ(static_cast<int>(mid.g), 100);
    CHECK_EQ(static_cast<int>(mid.b), 25);
    const model::RgbColor end = lut.color_at(1.0f);
    CHECK_EQ(static_cast<int>(end.r), 100);
}

TEST(palette_clamps_out_of_range) {
    model::PaletteLut lut({model::RgbColor{0, 0, 0}, model::RgbColor{100, 100, 100}});
    CHECK_EQ(static_cast<int>(lut.color_at(-1.0f).r), 0);
    CHECK_EQ(static_cast<int>(lut.color_at(2.0f).r), 100);
}

// ---------------------------------------------------------------------------
// Ring buffer
// ---------------------------------------------------------------------------
TEST(ring_buffer_starts_empty) {
    model::RingBuffer<int> rb(4);
    CHECK(rb.empty());
    CHECK_EQ(rb.size(), static_cast<std::size_t>(0));
}

TEST(ring_buffer_pushes_and_indexes_by_age) {
    model::RingBuffer<int> rb(4);
    rb.push(1);
    rb.push(2);
    rb.push(3);
    CHECK_EQ(rb.size(), static_cast<std::size_t>(3));
    CHECK_EQ(rb.at(0), 1);
    CHECK_EQ(rb.at(2), 3);
    CHECK_EQ(rb.oldest(), 1);
    CHECK_EQ(rb.newest(), 3);
}

TEST(ring_buffer_overwrites_oldest_when_full) {
    model::RingBuffer<int> rb(3);
    rb.push(1);
    rb.push(2);
    rb.push(3);
    rb.push(4); // overwrites 1
    CHECK(rb.full());
    CHECK_EQ(rb.size(), static_cast<std::size_t>(3));
    CHECK_EQ(rb.at(0), 2);
    CHECK_EQ(rb.at(2), 4);
    rb.push(5); // overwrites 2
    CHECK_EQ(rb.at(0), 3);
    CHECK_EQ(rb.at(1), 4);
    CHECK_EQ(rb.at(2), 5);
}

TEST(ring_buffer_clear_resets) {
    model::RingBuffer<int> rb(3);
    rb.push(1);
    rb.push(2);
    rb.clear();
    CHECK(rb.empty());
    rb.push(9);
    CHECK_EQ(rb.newest(), 9);
}