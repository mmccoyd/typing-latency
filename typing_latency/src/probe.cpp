// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "probe.h"

#include <Arduino.h>
#include <ArduinoLog.h>

#include <algorithm>
#include <array>

#include "pattern/pattern.h"
#include "util/util.h"

namespace typing_latency_tester {

// Sampling parameters to find normal ranges
const int kSampleCnt = 40;
const int kDelayToSee = 400;  // ms

// == Private Helpers

// Returns light range sampled under sensor.
MinMax SampleLight(int sensor_pin) {
  // Sample many times, and some logging
  std::array<int, kSampleCnt> light;
  // for (int i = 0; i < kSampleCnt; ++i) {
  for (auto& s : light) {  // int i = 0; i < kSampleCnt; ++i) {
    s = analogRead(sensor_pin);
    Serial.print(String(" ") + s);
    delay(1);  // wait a little bit
  }
  Serial.println();
  // Find and return min max, and some logging
  MinMax minmax = MinMax(*std::min_element(begin(light), end(light)),
                         *std::max_element(begin(light), end(light)));
  minmax.SerialPrint();
  Serial.println();
  return minmax;
}

// Returns probe after typing pattern to screen, waiting, and sampling
Probe MeasurePattern(const Pattern& pat, int sensor_pin) {
  // Type pattern, wait a bit, sample light, clear pattern
  // Prep: Clear window needed
  pat.ClearAndAtSensor();
  delay(kDelayToSee);  // not really needed as we wait after next
  // A - (should be A)
  pat.AFromSensor();
  // A - as it will be repeated in real tests (in case above was off)
  pat.BFromA();
  pat.AFromB();
  delay(kDelayToSee);
  MinMax minmax_a = SampleLight(sensor_pin);
  // B
  pat.BFromA();
  delay(kDelayToSee);
  MinMax minmax_b = SampleLight(sensor_pin);
  // A - so we can exit
  pat.AFromB();
  // Final cleanup: Return to Sensor
  pat.SensorFromA();
  delay(kDelayToSee);  // Not really needed here, but good cleanup

  return Probe(minmax_a, minmax_b, pat);
}

// == Core class

Probe Probe::Create(const Pattern& pattern, int sensor_pin) {
  // Sample A and B light levels
  Log.noticeln("-- Sampling to find pattern A B normal ranges --");
  Probe probe = MeasurePattern(pattern, sensor_pin);

  // Return probe
  return probe;
}
}  // namespace typing_latency_tester
