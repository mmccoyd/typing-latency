// Median, time, and MAD brightness from doing a short burst of readings
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_H_

#include "../data_types.h"
#include "pal/board.h"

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
  explicit Sample(Board& board, impl::Microseconds reference);
  /// Create from values: time from a reference, median, and MAD
  Sample(impl::Microseconds time, Brightness median, Brightness mad)
      : time_(time), median_(median), mad_(mad) {}

  /// Median brightness
  [[nodiscard]] Brightness Median() const { return median_; }
  /// Median Absolute  Deviation (MAD) from the median brightness
  [[nodiscard]] Brightness Mad() const { return mad_; }
  /// Time when taking the sample began
  [[nodiscard]] impl::Microseconds Time() const { return time_; }

 private:
  // The public methods are const,
  // but the data isn't, to make creation simpler.
  impl::Microseconds time_{0_us};
  Brightness median_{0};
  Brightness mad_{0};
};
}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_H_
