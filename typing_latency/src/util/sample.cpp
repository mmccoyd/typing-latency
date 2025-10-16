// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "sample.h"

#include <Arduino.h>

namespace typing_latency_tester {

Sample get_sample_micros(int sensor_pin) {
  return Sample(analogRead(sensor_pin), micros());
}

}  // namespace typing_latency_tester
