// Series of Samples
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_ARRAY_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_ARRAY_H_

#include <array>
#include <functional>

#include "../data_types.h"
#include "pal/board.h"
#include "pal/print.h"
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
  /// Start the first sample at an even millisecond delay from the
  /// reference microseconds.
  SampleArray(Board& board,
              impl::Microseconds reference,  /// reference start microseconds
              const std::function<bool(Brightness brightness)>&
                  finished);  /// tells when to stop sampling

  /// Sample n times
  SampleArray(Board& board, uint n);

  /// Sample brightness until target is met and stayed at or beyond
  ///
  /// Start the first sample at an even millisecond delay from the
  /// reference microseconds.
  ///
  /// For example, with five samples prior to reaching the target,
  /// kSamplesExtraSatisfy = 10, and kSamplesExtraTail = 40,
  /// this would record a latency index of 5 and 56 samples.
  ///
  /// ```
  /// pre goal:   01234
  /// satisfy b goal:  0
  /// extra satisfying: 0123456789
  /// extra tail:                 0123456789012345678901234567890123456789
  /// index:      012345678901234567890123456789012345678901234567890123456789
  /// ```
  SampleArray(Board& board,
              impl::Microseconds reference,  /// reference start microseconds
              Brightness brightness_tgt, Direction direction);

  // Prints

  /// Print all, readable within JSON: median, MAD, time_ms
  ///
  /// As indented lines, with newline and default trailing comma, but no braces
  void Print(TltPrint& out, bool trailing_comma = true) const;
  /// Print brightness only, readable within JSON, prefixed by "    <key>: "
  ///
  /// As indented line, but no enclosing braces nor comma newline
  void PrintBright(TltPrint& out, const char* key) const;

  /// Debug line of contents: count; times and brights of 0, lat, last; cross
  void PrintDebug(TltPrint& out) const;

  // Convert

  /// Sample to get MinMax range, using a SampleArray
  [[nodiscard]] MinMax ToMinMax() const;

  // Data raw

  std::array<Sample, N> samples_;
  uint samples_cnt_{0};  /// How many samples are in sample array

  // Data derived

  bool has_latency_{false};  /// A latency index has been computed
  uint latency_idx_{0};      /// Index when target transition range is reached
  impl::Milliseconds latency_{0};

  /// The `B` goal line was crossed and its interpolated time recorded.
  ///
  /// False means no latency, sampling started already past the goal,
  /// or no samples.
  bool has_cross_{false};
  /// Time the `B` goal line was crossed, interpolated between samples,
  /// from the same reference as Sample::Time().
  ///
  /// Microsecond resolution as some of that resolution can be captured.
  ///
  /// Use: Syncing to the monitor refresh interval.
  impl::Microseconds cross_us_{0};
};

extern template class SampleArray<kSamplesSmall>;
extern template class SampleArray<kSamplesLarge>;

/// Small SampleArray for short baseline measurements
using SampleArraySmall = SampleArray<kSamplesSmall>;
/// Large SampleArray for longer change over time traces
using SampleArrayLarge = SampleArray<kSamplesLarge>;

/// Sample to get MinMax range, using a SampleArray
MinMax GetMinMax(Board& board);

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_SAMPLE_ARRAY_H_
