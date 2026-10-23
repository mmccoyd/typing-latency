// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sample.h"

#include <algorithm>
#include <array>
#include <cstdint>

#include "ms_window.h"

namespace typing_latency_tester {

namespace {
/// Sensor readings SampleBurst takes
constexpr auto kBurstSamples = 9;
/// Delay between SampleBurst readings (at minimum)
constexpr auto kMicroDelay = impl::Microseconds(50);
}  // namespace

Sample::Sample(Board& board, impl::Microseconds reference)
    : time_(board.micros() - reference) {
  constexpr auto mid_idx = kBurstSamples / 2;
  // Get samples
  std::array<Brightness, kBurstSamples> samps;
  for (auto& samp : samps) {
    samp = board.Read();
    board.delayMicroseconds(kMicroDelay);
  }
  // Save mean, rounded half up to whole codes, as the burst path is
  // whole-code throughout: reads are never negative
  int32_t sum = 0;
  for (const auto& samp : samps) {
    sum += samp.value();
  }
  mean_ =
      SubSampleFromCodes(Brightness{(sum + kBurstSamples / 2) / kBurstSamples});
  // Save median
  std::sort(samps.begin(), samps.end());
  median_ = samps[mid_idx];
  // Convert to absolute deviations from median
  std::transform(samps.begin(), samps.end(), samps.begin(),
                 [&](Brightness samp) { return abs(samp - median_); });
  // Save median absolute deviation
  std::sort(samps.begin(), samps.end());
  mad_ = samps[mid_idx];
}

}  // namespace typing_latency_tester
