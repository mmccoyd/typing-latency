// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "probe.h"

#include "board/log.h"
#include "util/sample.h"

namespace typing_latency_tester {

// Sampling delay to find normal ranges
const auto kDelayToSee = impl::Milliseconds(400);  // ms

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
  min_max_a = SampleLight(sensor_pin);
  // B
  pat.BFromA();
  board.delay(kDelayToSee);
  min_max_b = SampleLight(sensor_pin);
  // A - so we can exit
  pat.AFromB();
  // Final cleanup: Return to Sensor
  pat.SensorFromA();
  board.delay(kDelayToSee);  // Not really needed here, but good cleanup
}

}  // namespace typing_latency_tester
