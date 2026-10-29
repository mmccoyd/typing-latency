// Median, mean, time, and MAD brightness of one millisecond of the sensor
// stream
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_H_

#include "data_types.h"

namespace typing_latency_tester {

/// Mean, median, and MAD brightness, and time, of the 500 stream reads
/// in the millisecond window centered on its time
///
/// A read-only record: set once by its constructor, read through getters.
///
/// Made by `Reduce` in `ms_window.h`, which is where the window and its
/// reductions are described.
///
/// The mean is the light the window averaged, where under PWM or a
/// mid-window edge the median snaps to one level. It's in the sub-sample's
/// unit, `1 / kSubSampleScale` code, rounded to whole codes only when sent.
/// The median absolute deviation (MAD) is of the raw reads around the
/// median, so it reports the sensor noise.
///
/// The time is from some external reference,
/// the press, and is the window's center, so it names the ms the sample
/// stands for.
class Sample {
 public:
  /// Create as all zeros
  Sample() = default;
  /// Create from values: mean, median, MAD, and time from a reference
  Sample(CleanedBright mean, RawBright median, RawBright mad,
         impl::Microseconds time)
      : mean_(mean), median_(median), mad_(mad), time_(time) {}

  /// Mean brightness, in units of `1 / kSubSampleScale` code
  [[nodiscard]] CleanedBright Mean() const { return mean_; }
  /// Median brightness
  [[nodiscard]] RawBright Median() const { return median_; }
  /// MAD: Median Absolute Deviation from the median brightness
  [[nodiscard]] RawBright Mad() const { return mad_; }
  /// Millisecond of the sample, from the reference
  [[nodiscard]] impl::Microseconds Time() const { return time_; }

 private:
  // The public methods are const,
  // but the data isn't, to make creation simpler.
  CleanedBright mean_{0};
  RawBright median_{0};
  RawBright mad_{0};
  impl::Microseconds time_{0_us};
};
}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_H_
