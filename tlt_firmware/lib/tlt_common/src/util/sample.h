// Median, mean, time, and MAD brightness from doing a short burst of readings
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_H_

#include "../data_types.h"
#include "pal/board.h"

namespace typing_latency_tester {

/// Median, mean, time, and MAD brightness from doing nine readings 50 us
/// apart
///
/// With starting Microseconds from some external reference
/// and median absolute deviation (MAD) of those readings from
/// the median.
/// The mean is the light the window averaged, where under PWM or a
/// mid-window edge the median snaps to one level. It's in the sub-sample's
/// unit, `1 / kSubSampleScale` code, rounded to whole codes only when sent.
class Sample {
 public:
  /// Create as all zeros
  Sample() = default;
  /// Create by reading sensor
  explicit Sample(Board& board, impl::Microseconds reference);
  /// Create from values: time from a reference, median, MAD, and mean
  Sample(impl::Microseconds time, Brightness median, Brightness mad,
         CleanedBright mean)
      : time_(time), median_(median), mad_(mad), mean_(mean) {}

  /// Median brightness
  [[nodiscard]] Brightness Median() const { return median_; }
  /// Median Absolute  Deviation (MAD) from the median brightness
  [[nodiscard]] Brightness Mad() const { return mad_; }
  /// Mean brightness, in units of `1 / kSubSampleScale` code
  [[nodiscard]] CleanedBright Mean() const { return mean_; }
  /// Time when taking the sample began
  [[nodiscard]] impl::Microseconds Time() const { return time_; }

 private:
  // The public methods are const,
  // but the data isn't, to make creation simpler.
  impl::Microseconds time_{0_us};
  Brightness median_{0};
  Brightness mad_{0};
  CleanedBright mean_{0};
};
}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_H_
