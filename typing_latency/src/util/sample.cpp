// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "sample.h"

#include <Arduino.h>

#include <array>

#include "chrono.h"

namespace typing_latency_tester {

// Sampling parameter to find normal ranges
const int kSampleCnt = 40;

Sample GetSampleMillis(int sensor_pin) {
  return Sample(analogRead(sensor_pin), impl::Milliseconds(millis()));
}

MinMax SampleLight(int sensor_pin) {
  // Sample many times, and some logging
  std::array<int, kSampleCnt> light;
  for (auto& s : light) {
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

}  // namespace typing_latency_tester
