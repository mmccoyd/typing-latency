// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "sample.h"

#include <algorithm>
#include <array>

#include "board/board.h"

namespace typing_latency_tester {

namespace {
/// Sensor readings SampleBurst takes
constexpr auto kBurstSamples = 9;
/// Delay between SampleBurst readings (at minimum)
constexpr auto kMicroDelay = impl::Microseconds(50);
}  // namespace

Sample::Sample(const Sensor& sensor, impl::Microseconds reference)
    : time_(board.micros() - reference) {
  constexpr auto mid_idx = kBurstSamples / 2;
  // Get samples
  std::array<int, kBurstSamples> samps;
  for (auto& samp : samps) {
    samp = sensor.Read();
    board.delayMicroseconds(kMicroDelay);
  }
  // Save median
  std::sort(samps.begin(), samps.end());
  brightness_ = samps[mid_idx];
  // Convert to absolute deviations from median
  std::transform(samps.begin(), samps.end(), samps.begin(),
                 [&](int samp) { return abs(samp - brightness_); });
  // Save median absolute deviation
  std::sort(samps.begin(), samps.end());
  mad_ = samps[mid_idx];
}

}  // namespace typing_latency_tester
