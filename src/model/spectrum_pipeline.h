/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "dsp.h"

#include <complex>
#include <cstddef>
#include <vector>

namespace model {

// The full spectrum chain: Hann window -> FFT -> magnitude -> dB -> IIR
// smoothing -> AGC normalisation into [0, 1]. One instance owns the frame
// scratch buffers and smoothing/AGC state so steady-state processing allocates
// nothing; a frame that does not match the configured size is ignored.
class SpectrumPipeline {
  public:
    // frame_size must be a power of two >= 2 for FFT to run.
    explicit SpectrumPipeline(std::size_t frame_size = 128,
                              float smoothing_alpha = 0.35f,
                              float floor_db = -90.0f,
                              float ceiling_db = -10.0f,
                              float attack = 0.45f,
                              float release = 0.08f);

    // Processes one time-domain frame. Returns the smoothed, normalised bins
    // (frame_size/2 + 1 of them). Wrong-sized input returns the previous
    // output unchanged.
    const std::vector<float>& process(const std::vector<float>& samples);

    std::size_t frame_size() const { return frame_size_; }
    std::size_t bins() const { return normalised_.size(); }
    const AgcNormalizer& agc() const { return agc_; }

  private:
    std::size_t frame_size_;
    std::vector<float> window_;
    std::vector<std::complex<float>> scratch_;
    IirSmoother smoother_;
    AgcNormalizer agc_;
    std::vector<float> magnitudes_;
    std::vector<float> db_;
    std::vector<float> normalised_;
};

} // namespace model
