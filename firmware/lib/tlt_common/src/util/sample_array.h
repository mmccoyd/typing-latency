// Series of Samples
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_ARRAY_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_ARRAY_H_

#include <Adafruit_USBD_CDC.h>
#include <Print.h>

#include <array>
#include <functional>

#include "../system/chrono.h"
#include "board/sensor.h"
#include "sample.h"
#include "util.h"

namespace typing_latency_tester {

/// Size of SampleArraySmall
constexpr std::size_t kSamplesSmall = 20;
/// Size of SampleArrayLarge
constexpr std::size_t kSamplesLarge = 600;

/// Array of Samples, started 1 ms apart
template <std::size_t N>
class SampleArray {
 public:
  SampleArray() = default;

  /// Create by sampling sensor. Sample starts are separated by 1 ms.
  ///
  /// Start first sample at an even millisecond delay from the
  /// reference microseconds.
  SampleArray(const Sensor& sensor,
              impl::Microseconds reference,  /// reference start microseconds
              const std::function<bool(int brigtness)>&
                  finished);  /// tells when to stop sampling

  /// Sample n times
  SampleArray(const Sensor& sensor, uint n);

  SampleArray(const Sensor& sensor,
              impl::Microseconds reference,  /// reference start microseconds
              int brightness_tgt, Direction direction);

  // Prints

  /// Print all, readable within JSON: median, MAD, time_ms
  ///
  /// As indented lines, with newline and default trailing comma, but no braces
  void Print(arduino::Print& out = Serial, bool trailing_comma = true) const;
  /// Print brightness only, readable within JSON, prefixed by "    <key>: "
  ///
  /// As indented line, but no enclosing braces nor comma newline
  void PrintBright(arduino::Print& out, const char* key) const;

  // Convert

  /// Sample to get MinMax range, using a SampleArray
  MinMax ToMinMax() const;

  // Data raw

  std::array<Sample, N> samples_;
  uint samples_cnt_{0};  /// How many samples are in sample array

  // Data derived

  bool has_latency_{false};  /// A latency index has been computed
  uint latency_idx_{0};      /// Index when target transition range is reached
  impl::Milliseconds latency_{0};
};

extern template class SampleArray<kSamplesSmall>;
extern template class SampleArray<kSamplesLarge>;

/// Small SampleArray for short baseline measurements
using SampleArraySmall = SampleArray<kSamplesSmall>;
/// Large SampleArray for longer change over time traces
using SampleArrayLarge = SampleArray<kSamplesLarge>;

/// Sample to get MinMax range, using a SampleArray
MinMax GetMinMax(Sensor& sensor);

}  // namespace typing_latency_tester

#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_ARRAY_H_
