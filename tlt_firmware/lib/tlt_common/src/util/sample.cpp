// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sample.h"

#include <algorithm>
#include <array>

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
