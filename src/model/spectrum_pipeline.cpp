/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "spectrum_pipeline.h"

#include <cmath>

namespace model {

SpectrumPipeline::SpectrumPipeline(std::size_t frame_size,
                                   float smoothing_alpha,
                                   float floor_db,
                                   float ceiling_db,
                                   float attack,
                                   float release)
    : frame_size_(frame_size),
      window_(hann_window(frame_size)),
      scratch_(frame_size),
      smoother_(frame_size / 2 + 1, smoothing_alpha),
      agc_(floor_db, ceiling_db, attack, release),
      magnitudes_(frame_size / 2 + 1),
      db_(frame_size / 2 + 1),
      normalised_(frame_size / 2 + 1, 0.0f) {
}

const std::vector<float>& SpectrumPipeline::process(const std::vector<float>& samples) {
    if (samples.size() != frame_size_ || frame_size_ < 2) {
        return normalised_;
    }

    for (std::size_t i = 0; i < frame_size_; ++i) {
        scratch_[i] = std::complex<float>(samples[i] * window_[i], 0.0f);
    }
    if (!fft(scratch_)) {
        return normalised_;
    }
    // In-place magnitudes: same result as real_magnitudes() without a fresh
    // vector every frame.
    for (std::size_t i = 0; i < magnitudes_.size(); ++i) {
        magnitudes_[i] = std::abs(scratch_[i]);
    }
    for (std::size_t i = 0; i < magnitudes_.size(); ++i) {
        db_[i] = magnitude_to_db(magnitudes_[i], agc_.floor_db());
    }
    const std::vector<float>& smoothed = smoother_.process(db_);
    normalised_ = agc_.process(smoothed);
    return normalised_;
}

} // namespace model
