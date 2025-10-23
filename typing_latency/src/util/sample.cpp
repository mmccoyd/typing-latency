// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "sample.h"

#include <algorithm>
#include <array>

#include "../board/board.h"

namespace typing_latency_tester {

// Sampling parameter to find normal ranges
const int kSampleCnt = 40;

Sample GetSampleMillis(int sensor_pin) {
  return Sample(board.analogRead(sensor_pin), board.millis());
}

MinMax SampleLight(int sensor_pin) {
  // Sample many times, and some logging
  std::array<int, kSampleCnt> light;
  for (auto& s : light) {
    s = board.analogRead(sensor_pin);
    board.print(" ");
    board.print(s);
    board.delay(impl::Milliseconds(1));  // wait a little bit
  }
  board.println();
  // Find and return min max, and some logging
  MinMax minmax = MinMax(*std::min_element(begin(light), end(light)),
                         *std::max_element(begin(light), end(light)));
  minmax.SerialPrint();
  board.println();
  return minmax;
}

// Sample Burst

}  // namespace typing_latency_tester
