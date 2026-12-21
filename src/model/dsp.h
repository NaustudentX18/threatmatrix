/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <complex>
#include <cstddef>
#include <cstdint>
#include <vector>

// Pure signal-processing core for the M2 visualisation engine. No LVGL, no
// device access: every function here is host-testable in isolation. The
// widgets (spectrum / waterfall / rssi chart) consume these primitives; they
// are deliberately kept free of rendering concerns so DSP correctness can be
// proven with unit tests before any pixel is drawn.
namespace model {

// ---------------------------------------------------------------------------
// Window
// ---------------------------------------------------------------------------
// Symmetric Hann window of length n: w[i] = 0.5 * (1 - cos(2*pi*i/(n-1))).
// Tapers the frame edges to reduce spectral leakage before the FFT. n >= 2;
// for n < 2 an all-ones window of length max(n,1) is returned.
std::vector<float> hann_window(std::size_t n);

// ---------------------------------------------------------------------------
// FFT
// ---------------------------------------------------------------------------
// In-place iterative radix-2 (Cooley-Tukey) forward FFT. `samples` must hold
// a power-of-two number of elements (>= 2); otherwise the call returns false
// and leaves the buffer untouched. Unnormalised: peak amplitude scales with n.
bool fft(std::vector<std::complex<float>>& samples);

// Linear magnitudes of a real-input FFT. Given the complex FFT of n samples
// whose imaginary parts were zero, returns the n/2 + 1 unique bins
// (bin 0 = DC .. bin n/2 = Nyquist) as |X[k]|.
std::vector<float> real_magnitudes(const std::vector<std::complex<float>>& spectrum);

// ---------------------------------------------------------------------------
// dB conversion
// ---------------------------------------------------------------------------
// Linear magnitude to decibels: 20 * log10(magnitude), never below
// `floor_db` (a non-positive magnitude maps exactly to `floor_db`, so the
// result is always finite).
float magnitude_to_db(float magnitude, float floor_db);

// ---------------------------------------------------------------------------
// IIR averaging
// ---------------------------------------------------------------------------
// Single-pole IIR (exponential moving average): out = alpha*sample +
// (1-alpha)*previous. `alpha` is clamped to (0, 1]; alpha == 1 passes the
// sample through unchanged, smaller alpha smooths harder.
float iir_step(float previous, float sample, float alpha);

// Per-bin IIR smoother that keeps its state across frames, used to average
// successive spectrum frames. Bins are independent; the first process() seeds
// state from the first frame so the output starts equal to the input.
class IirSmoother {
  public:
    explicit IirSmoother(std::size_t bins, float alpha);

    // Smooth `frame` (length must equal the bin count) and return the smoothed
    // frame. State persists between calls.
    const std::vector<float>& process(const std::vector<float>& frame);

    // Drop state so the next process() seeds fresh from its input.
    void reset();

    std::size_t bins() const { return state_.size(); }

  private:
    std::vector<float> state_;
    float alpha_;
    bool seeded_ = false;
};

// ---------------------------------------------------------------------------
// AGC (automatic gain control)
// ---------------------------------------------------------------------------
// Tracks a display floor/ceiling and maps a dB frame into normalised [0, 1]
// values for rendering. In auto mode the floor/ceiling chase the observed
// min/max with separate attack (rise) and release (fall) coefficients; in
// manual mode the caller-fixed floor/ceiling are used verbatim.
class AgcNormalizer {
  public:
    AgcNormalizer(float floor_db, float ceiling_db, float attack, float release);

    // Update tracking from `frame` and return each value normalised to [0,1].
    // An empty frame is a no-op that returns empty.
    std::vector<float> process(const std::vector<float>& frame);

    // Pin the range to fixed values and stop auto-tracking.
    void set_manual(float floor_db, float ceiling_db);
    // Resume auto-tracking.
    void set_auto();
    bool manual() const { return manual_; }

    float floor_db() const { return floor_; }
    float ceiling_db() const { return ceiling_; }

  private:
    float floor_;
    float ceiling_;
    float attack_;
    float release_;
    bool manual_ = false;
};

// ---------------------------------------------------------------------------
// Palette
// ---------------------------------------------------------------------------
struct RgbColor {
    std::uint8_t r{0};
    std::uint8_t g{0};
    std::uint8_t b{0};
};

// Samples a fixed list of colour stops by normalised position: t == 0 returns
// the first stop, t == 1 the last, intermediate t linearly interpolates
// between the surrounding stops. `t` is clamped to [0, 1]. An empty LUT yields
// black; a one-entry LUT returns that entry for any t.
class PaletteLut {
  public:
    explicit PaletteLut(std::vector<RgbColor> stops);

    RgbColor color_at(float t) const;
    std::size_t size() const { return stops_.size(); }

  private:
    std::vector<RgbColor> stops_;
};

} // namespace model