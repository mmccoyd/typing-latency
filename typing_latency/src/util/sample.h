// Statistics from burst of brightness readings
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UTIL_SAMPLE_H_
#define TYPING_LATENCY_SRC_UTIL_SAMPLE_H_

#include <array>
#include <functional>

#include "../board/board.h"
#include "../system/chrono.h"
#include "util.h"

namespace typing_latency_tester {

/// Sample summary statistics of nine readings 50 us apart
///
/// With start Microseconds from some external reference.
class Sample {
 public:
  /// Create as all zeros
  Sample() = default;
  /// Create by reading sensor
  Sample(int sensor_pin, impl::Microseconds reference);

  int Median() const { return median_; }
  /// Median Absolute  Deviation from the median
  int Mad() const { return mad_; }
  impl::Microseconds Start_us() const { return start_us_; }

 private:
  impl::Microseconds start_us_ = impl::Microseconds(0);
  int median_ = 0;
  int mad_ = 0;  /// Median Absolute Deviation from median
};

/// Array of Samples, started 1 ms apart
class SampleArray {
 public:
  SampleArray() = default;
  /// Create by sampling sensor. Sample starts are separated by 1 ms.
  ///
  /// Start first sample at an even millisecond delay from the
  /// reference microseconds.
  SampleArray(int sensor_pin,                /// pin with sensor
              impl::Microseconds reference,  /// reference start microseconds
              const std::function<bool(int brigtness)>&
                  finished);  /// tells when to stop sampling
                              // tgt bright
  // over under
  //
  // config
  // tgt samples
  // extra tail samples

  /// Print median, MAD, time in ms on separate lines to Serial
  void Print() const;

  /// Number of milliseconds to sample for
  static constexpr int kArrayBursts = 200;

  std::array<Sample, kArrayBursts> bursts_;
  uint samples_ = 0;
};

/// Sample to get MinMax range, using a SampleArray
MinMax GetMinMax(int sensor_pin);

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_UTIL_SAMPLE_H_
