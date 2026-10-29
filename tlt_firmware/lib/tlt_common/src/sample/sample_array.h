// Series of Samples, one per millisecond of the sensor stream
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_ARRAY_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_ARRAY_H_

#include <array>
#include <functional>

#include "data_types.h"
#include "pal/board.h"
#include "pal/print.h"
#include "sample/ms_window.h"
#include "sample/sample.h"
#include "sample/util.h"

namespace typing_latency_tester {

/// Size of SampleArraySmall
constexpr std::size_t kSamplesSmall = 20;
/// Size of SampleArrayLarge
constexpr std::size_t kSamplesLarge = 600;

/// Array of Samples, 1 ms apart, each reduced from the stream's millisecond
/// window centered on its time: sample `n` is ms `n` from the reference.
///
/// Each constructor consumes the stream a ms at a time, blocking until the
/// ms has landed, so it keeps pace with the stream rather than timing
/// itself. The reference must be at least half a ms into the stream,
/// since ms 0's window opens before it.
/// Normal press timestamps satisfy this.
///
/// A ms the stream couldn't deliver, lapped, overflowed, or stalled, ends
/// the array there with the samples before it kept, and is logged; nothing
/// is filled in or retried, as the reads can't be trusted.
template <std::size_t N>
class SampleArray {
 public:
  SampleArray() = default;

  /// Sample from the reference until `finished` says so, or the array is
  /// full.
  SampleArray(Board& board,
              impl::Microseconds reference,  /// reference start microseconds
              const std::function<bool(RawBright brightness)>&
                  finished);  /// tells when to stop sampling

  /// Sample n times, from now
  SampleArray(Board& board, uint n);

  /// Sample brightness until the goal is met and stayed at or beyond, as
  /// `CrossingTracker` confirms it among the sub-samples, then for a tail.
  /// The `B` goal line is in the sub-samples' unit, as `Baseline` makes it.
  ///
  /// `latency_idx_` is the ms holding the
  /// first sub-sample when the `B` goal line
  /// was first satisfied and then stayed satisfied.
  /// Sampling goes on `kSamplesExtraSatisfy + kSamplesExtraTail`
  /// past it, the wait the tracker already spent being part of that.
  /// For example, with five ms short of the goal,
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
              CleanedBright brightness_tgt, Direction direction);

  // Prints

  /// Print all, readable within JSON: mean, median, and MAD in whole codes; ms
  ///
  /// As indented lines, with newline and default trailing comma, but no braces
  void Print(TltPrint& out, bool trailing_comma = true) const;
  /// Print the ms means only, in whole codes, readable within JSON,
  /// prefixed by "    <key>: "
  ///
  /// As indented line, but no enclosing braces nor comma newline
  void PrintBright(TltPrint& out, const char* key) const;

  /// Debug line of contents: count; times and brights of 0, lat, last; cross
  void PrintDebug(TltPrint& out) const;

  // Convert

  /// The range the sub-samples spanned,
  /// what a crossing wait compares against.
  /// It's a range that is a little wider than a MinMax on the ms means
  /// would create, as each ms mean averages 20 sub-samples.
  /// Zeros when empty.
  [[nodiscard]] MinMax ToMinMax() const;

  // Data raw

  std::array<Sample, N> samples_;
  uint samples_cnt_{0};  /// How many samples are in sample array

  /// Lowest and highest sub-sample over every ms taken, so the baseline's
  /// ranges see the same troughs the wait does.
  /// The samples themselves keep only the ms reductions,
  /// not the sub-sample ranges.
  CleanedBright sub_min_{0};
  CleanedBright sub_max_{0};

  // Data derived

  bool has_latency_{false};  /// A latency index has been computed
  uint latency_idx_{0};      /// Index when target transition range is reached
  impl::Milliseconds latency_{0};

  /// The `B` goal line was crossed and its interpolated time recorded.
  ///
  /// False means no latency, sampling started already past the goal,
  /// the goal was crossed before the reference, or no samples.
  bool has_cross_{false};
  /// Time the `B` goal line was crossed, interpolated between the
  /// straddling pair of sub-samples, from the same reference as
  /// Sample::Time(); it needn't fall on a sample or a sub-sample.
  ///
  /// Microsecond resolution as some of that resolution can be captured.
  ///
  /// Use: Syncing to the monitor refresh interval.
  impl::Microseconds cross_us_{0};

 private:
  /// Keep ms `n`'s window: its sample, and its sub-samples' span folded
  /// into the array's
  void Store(uint32_t n, const MsWindow& window);
};

extern template class SampleArray<kSamplesSmall>;
extern template class SampleArray<kSamplesLarge>;

/// Small SampleArray for short baseline measurements
using SampleArraySmall = SampleArray<kSamplesSmall>;
/// Large SampleArray for longer change over time traces
using SampleArrayLarge = SampleArray<kSamplesLarge>;

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_ARRAY_H_
