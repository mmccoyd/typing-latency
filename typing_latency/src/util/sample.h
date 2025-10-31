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

/// Median brightness from nine sensor readings 50 us apart
///
/// With starting Microseconds from some external reference
/// and median absolute deviation (MAD) of those readings from
/// the median.
class Sample {
 public:
  /// Create as all zeros
  Sample() = default;
  /// Create by reading sensor
  explicit Sample(impl::Microseconds reference);

  /// Median brightness
  int Brightness() const { return brightness_; }
  /// Median Absolute  Deviation (MAD) from the median brightness
  int Mad() const { return mad_; }
  /// Time when taking the sample began
  impl::Microseconds Time() const { return time_; }

 private:
  // The public methods are const,
  // but the data isn't, to make creation simpler.
  impl::Microseconds time_ = impl::Microseconds(0);
  int brightness_ = 0;
  int mad_ = 0;
};

/// Array of Samples, started 1 ms apart
class SampleArray {
 public:
  SampleArray() = default;

  /// Create by sampling sensor. Sample starts are separated by 1 ms.
  ///
  /// Start first sample at an even millisecond delay from the
  /// reference microseconds.
  SampleArray(impl::Microseconds reference,  /// reference start microseconds
              const std::function<bool(int brigtness)>&
                  finished);  /// tells when to stop sampling

  SampleArray(impl::Microseconds reference,  /// reference start microseconds
              int brightness_tgt, Direction direction);

  /// Print median, MAD, time in ms on separate lines to Serial
  void Print() const;

  /// Number of milliseconds to sample for
  static constexpr int kArrayBursts = 200;

  std::array<Sample, kArrayBursts> samples_;
  uint samples_cnt_ =
      0;  /// how many samples are in first part of sample array.
  bool has_latency_ = false;  /// A latency index has been computed
  uint latency_idx_ = 0;      /// Index when target transition range is reached
};

/// Sample to get MinMax range, using a SampleArray
MinMax GetMinMax();

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_UTIL_SAMPLE_H_
