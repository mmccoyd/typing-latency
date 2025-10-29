// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "probe.h"

#include <climits>

#include "board/log.h"
#include "util/sample_burst.h"
#include "util/util.h"

namespace typing_latency_tester {
namespace {
/// Delay after typing and before measuring to find normal brightness range
constexpr impl::Milliseconds kDelayToSee{400};

/// Samples to take to find A and B MinMax ranges
const uint kSamplesToTake{50};

/// Sample to get MinMax range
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
}  // namespace

// Returns probe after typing pattern to screen, waiting, and sampling
Probe::Probe(const Pattern& pat, int sensor_pin) : valid(true) {
  log.noticeln("-- Sampling to find pattern A B normal ranges --");
  // Type pattern, wait a bit, sample light, clear pattern

  // Prep: Clear window needed
  pat.ClearAndAtSensor();
  board.delay(kDelayToSee);  // not really needed as we wait after next

  // A - (should be A)
  pat.AFromSensor();

  // A - as it will be repeated in real tests (in case above was off)
  pat.BFromA();
  pat.AFromB();
  board.delay(kDelayToSee);
  min_max_a = GetMinMax(sensor_pin);

  // B
  pat.BFromA();
  board.delay(kDelayToSee);
  min_max_b = GetMinMax(sensor_pin);

  // A - so we can exit
  pat.AFromB();

  // Final cleanup: Return to Sensor
  pat.SensorFromA();
  board.delay(kDelayToSee);  // Not really needed here, but good cleanup
}

}  // namespace typing_latency_tester
