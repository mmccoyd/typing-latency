// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "sample_burst.h"

#include <algorithm>
#include <climits>

#include "../board/board.h"

namespace typing_latency_tester {

namespace {
/// Sensor readings taken for one SampleBurst
const auto kBurstSamples = 9;
/// Delay between SampleBurst readings (at minimum)
const auto kMicroDelay = impl::Microseconds(50);
/// Samples to take to find A and B MinMax ranges
const uint kSamplesToTake{50};

}  // namespace

// SampleBurst

SampleBurst::SampleBurst(int sensor_pin, impl::Microseconds reference)
    : start_us_(board.micros() - reference) {
  // Get samples
  std::array<int, kBurstSamples> samps;
  for (auto& samp : samps) {
    samp = board.analogRead(sensor_pin);
    board.delayMicroseconds(kMicroDelay);
  }

  // Record end sampling time
  end_us_ = board.micros() - reference;

  // Sort and store quartiles
  std::sort(samps.begin(), samps.end());
  q_brightness_ = {samps[0], samps[2], samps[4], samps[6], samps[8]};

  // Compute median absolute deviation
  const auto median = samps[4];
  std::array<int, kBurstSamples> devi;
  for (auto i = 0; i < kBurstSamples; ++i) {
    devi[i] = abs(samps[i] - median);
  }
  std::sort(devi.begin(), devi.end());
  mad_ = devi[4];
}

// SampleBurstArray

SampleBurstArray::SampleBurstArray(int sensor_pin, impl::Microseconds reference,
                                   const std::function<bool(int)>& finished) {
  // Wait until even ms difference, then record bursts
  const auto target = (reference.count() % 1000) + 1000;
  const auto start_low = board.micros().count() % 1000;
  const auto start_delay = (target - start_low) % 1000;
  board.delayMicroseconds(impl::Microseconds(start_delay));
  auto i = 0;
  for (; i < kArrayBursts; ++i) {
    // Get burst, then delay till start of next burst
    bursts_[i] = SampleBurst(sensor_pin, reference);
    const auto now_low = board.micros().count() % 1000;
    const auto delay = (target - now_low) % 1000;
    board.delayMicroseconds(impl::Microseconds(delay));
    if (finished(bursts_[i].Median())) {
      break;
    }
  }
  samples_ = i + 1;
}

void SampleBurstArray::Print() const {
  impl::PrintLine(
      bursts_, [](const SampleBurst& b) { return b.Median(); }, samples_,
      "median ");
  impl::PrintLine(
      bursts_, [](const SampleBurst& b) { return b.Mad(); }, samples_,
      "MAD    ");
  impl::PrintLine(
      bursts_, [](const SampleBurst& b) { return b.Start_us().count() / 1000; },
      samples_, "time_ms");
}

MinMax GetMinMax(int sensor_pin) {
  int min = INT_MAX;
  int max = INT_MIN;
  uint samples_need = kSamplesToTake;
  auto scanner = [&](int sample) -> bool {
    if (sample < min) {
      min = sample;
    }
    if (sample > max) {
      max = sample;
    }
    --samples_need;
    return samples_need == 0;
  };
  (void)SampleBurstArray(sensor_pin, board.micros(), scanner);
  return {min, max};
}

}  // namespace typing_latency_tester
