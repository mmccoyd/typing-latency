// Median, time, and MAD brightness from doing a short burst of readings
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_H_

#include "../system/chrono.h"
#include "board/sensor.h"

namespace typing_latency_tester {

/// Median, time, and MAD brightness from doing nine readings 50 us apart
///
/// With starting Microseconds from some external reference
/// and median absolute deviation (MAD) of those readings from
/// the median.
class Sample {
 public:
  /// Create as all zeros
  Sample() = default;
  /// Create by reading sensor
  explicit Sample(const Sensor& sensor, impl::Microseconds reference);

  /// Median brightness
  int Brightness() const { return brightness_; }
  /// Median Absolute  Deviation (MAD) from the median brightness
  int Mad() const { return mad_; }
  /// Time when taking the sample began
  impl::Microseconds Time() const { return time_; }

 private:
  // The public methods are const,
  // but the data isn't, to make creation simpler.
  impl::Microseconds time_{0_us};
  int brightness_{0};
  int mad_{0};
};
}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_H_
