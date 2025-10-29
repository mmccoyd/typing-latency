// Statistics from burst of brightness readings
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UTIL_SAMPLE_BURST_H_
#define TYPING_LATENCY_SRC_UTIL_SAMPLE_BURST_H_

#include <array>
#include <functional>

#include "../board/board.h"
#include "../system/chrono.h"
#include "sample.h"
#include "util.h"

namespace typing_latency_tester {

/// Sample burst summary statistics of nine samples 50 us apart
///
/// With start and end Microseconds from some external reference.
class SampleBurst {
 public:
  /// Create as all zeros
  SampleBurst() = default;
  /// Create by reading sensor
  SampleBurst(int sensor_pin, impl::Microseconds reference);

  int Min() const { return q_brightness_[0]; }
  int Q1() const { return q_brightness_[1]; }
  int Median() const { return q_brightness_[2]; }
  int Q3() const { return q_brightness_[3]; }
  int Max() const { return q_brightness_[4]; }
  /// Median Absolute  Deviation from the median
  int Mad() const { return mad_; }
  impl::Microseconds Start_us() const { return start_us_; }
  impl::Microseconds End_us() const { return end_us_; }

 private:
  impl::Microseconds start_us_ = impl::Microseconds(0);
  std::array<int, 5> q_brightness_ = {0, 0, 0, 0, 0};  /// Quartiles
  int mad_ = 0;  /// Median Absolute Deviation from median
  impl::Microseconds end_us_ = impl::Microseconds(0);
};

/// Array of SampleBursts, started 1 ms apart
class SampleBurstArray {
 public:
  SampleBurstArray() = default;
  /// Create by sampling sensor. SampleBurst starts are separated by 1 ms.
  ///
  /// Start first burst at an even millisecond delay from the
  /// reference microseconds.
  SampleBurstArray(
      int sensor_pin,                /// pin with sensor
      impl::Microseconds reference,  /// reference start microseconds
      const std::function<bool(int brigtness)>&
          finished);  /// tells when to stop sampling

  /// Print median, MAD, time in ms on separate lines to Serial
  void Print() const;

  /// Number of milliseconds to sample for
  static const int kArrayBursts = 200;

  std::array<SampleBurst, kArrayBursts> bursts_;
  uint samples_ = 0;
};

/// Sample to get MinMax range, using a SampleBurstArray
MinMax GetMinMax(int sensor_pin);

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_UTIL_SAMPLE_BURST_H_
