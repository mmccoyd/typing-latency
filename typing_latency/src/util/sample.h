// Sample with brightness and time, SampleBurst, SampleBurstArray
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UTIL_SAMPLE_H_
#define TYPING_LATENCY_SRC_UTIL_SAMPLE_H_

#include <array>

#include "../board/board.h"
#include "../system/chrono.h"
#include "util.h"

namespace typing_latency_tester {

// === Sample ===

/// Brightness and millisecond time of a sample
struct Sample {
  int bright;
  impl::Milliseconds time;

  explicit Sample(int bright = 0, impl::Milliseconds time = 0_ms)
      : bright(bright), time(time) {}
};

/// Get one sample from sensor, with its time stamp
Sample GetSampleMillis(int sensor_pin);

/// Returns MinMax of a fixed set of samples as a baseline or check.
MinMax SampleLight(int sensor_pin);

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_UTIL_SAMPLE_H_
