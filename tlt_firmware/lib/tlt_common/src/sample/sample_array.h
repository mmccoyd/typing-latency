// Series of Samples, one per millisecond of the sensor stream
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_ARRAY_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_ARRAY_H_

#include <array>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <type_traits>

#include "config.h"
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

/// Why a fill placed no latency: the wire's `latency_fail_reason`.
///
/// The wire also has `no_goal`, for sampling without a goal;
/// this firmware stops the run instead, so it has no such case.
enum class LatencyFail : uint8_t {
  /// The brightness was at or past the goal when sampling began, or
  /// crossed it before the press: the crossing wasn't caused by this press.
  kMetAtStart,
  /// The stream ended the array without a crossing confirmed,
  /// and before the array was full; `bright_fail_` says why.
  kSamplingFailed,
  /// The array filled without the brightness reaching the goal to stay.
  kNeverCrossed,
};

/// The wire's `latency_fail_reason` value, shared by `ab` and `end`
[[nodiscard]] const char* WireName(LatencyFail fail);

/// The wire's `bright_fail_reason` value for a stream error.
///
/// Shared by `start` and `ab`.
[[nodiscard]] const char* WireName(ReadsError error);

/// Array of Samples, 1 ms apart, each reduced from the stream's millisecond
/// window centered on its time: sample `n` is ms `n` from the reference.
///
/// Each constructor consumes the stream a ms at a time, blocking until the
/// ms has landed, so it keeps pace with the stream rather than timing
/// itself. The reference must be at least half a ms into the stream,
/// since ms 0's window opens before it.
/// Normal press timestamps satisfy this.
///
/// A ms the stream couldn't deliver (lapped, overflowed, or stalled):
/// - ends the array there with the samples before it kept
/// - is logged
/// - is recorded in `bright_fail_`.
///
/// Nothing is filled in or retried, as the reads can't be trusted.
///
/// With `kSubs`, it also keeps every subsample of each ms, in storage that
/// is zero length without it.
template <std::size_t N, bool kSubs = false>
class SampleArray {
 public:
  /// Construct empty
  SampleArray() = default;

  /// Construct by sampling from the reference until `finished` says so.
  ///
  /// Stops sampling if the array is full.
  SampleArray(Board& board,
              impl::Microseconds reference,  /// reference start microseconds
              const std::function<bool(RawBright brightness)>&
                  finished);  /// tells when to stop sampling

  /// Construct by sampling n times, from now
  SampleArray(Board& board, uint n);

  /// Sample brightness until the goal is met and stayed at or past, as
  /// `CrossingTracker` confirms it among the subsamples, plus a tail.
  /// The `B` goal line target is in the subsamples' unit,
  /// as `Baseline` makes it.
  ///
  /// Replaces whatever an earlier fill left, so one array can be reused
  /// across transitions.
  ///
  /// The resulting `latency_idx_` is the ms whose window holds the goal
  /// crossing, interpolated between the run's first subsample and the one
  /// before it: the nearest ms to the crossing, as windows are centered.
  /// A run starting a window can place the crossing in the window before,
  /// so the latency can be one less than the run's starting ms.
  ///
  /// A fill that places no crossing after the press has no latency, and
  /// `latency_fail_` says which way: see `LatencyFail`.
  /// A latency and a crossing come together or not at all.
  ///
  /// Sampling continues `kSamplingTailAfterHold` ms past the ms the hold
  /// check completes in.
  /// The subsamples control how much is sampled, as the hold counts them.
  /// A run starting partway into its ms completes partway into a later ms,
  /// and the tail follows that later ms.
  ///
  /// ## Examples
  ///
  /// A coarser sampling is used for illustration:
  /// 5 subsamples per ms, kBGoalHold = 3 ms,
  /// and kSamplingTailAfterHold = 2 ms;
  /// `A` is used for short of the goal; `B` for at or past it.
  ///
  /// If the run starts at ms 2's second subsample, the crossing lies
  /// between its first two subsamples, so `latency_idx_` is 2;
  /// its 15 subsamples complete in ms 5, and the array ends 2 ms later,
  /// at 8 samples.
  ///
  /// ```
  /// ms:             0     1     2     3     4     5     6     7
  /// subsamples:  AAAAA AAAAA ABBBB BBBBB BBBBB BBBBB BBBBB BBBBB
  /// goal hold:                 hhhh hhhhh hhhhh h
  /// tail:                                             ttttt ttttt
  /// ```
  ///
  /// If the run had started at ms 2's first subsample, the crossing
  /// would lie between ms 1's last subsample and ms 2's first, so
  /// `latency_idx_` would be 1 or 2, whichever window it lands in;
  /// the hold would complete in ms 4, and the array end at 7 samples.
  void Fill(Board& board,
            impl::Microseconds reference,  /// reference start microseconds
            CleanedBright brightness_tgt, Direction direction);

  // Prints

  /// Print a fill, readable within JSON: mean, median, and MAD in whole
  /// codes; ms; the latency; and any fail reasons.
  ///
  /// With no sample taken, the three statistics print as `[null]` and the
  /// ms as `[0]`. With no latency, it prints as `null` beside its reason.
  /// Only for an array `Fill` made, as only a fill sets that reason.
  ///
  /// As indented lines, with newline and default trailing comma, but no braces
  void Print(TltPrint& out, bool trailing_comma = true) const;
  /// Print the ms means only, in whole codes, readable within JSON,
  /// prefixed by "    <key>: "; printed as `[null]` if no sample was taken
  ///
  /// As indented line, but no enclosing braces nor comma newline
  void PrintBright(TltPrint& out, const char* key) const;

  /// Debug line of contents: count; times and brights of 0, lat, last; cross
  void PrintDebug(TltPrint& out) const;

  // Convert

  /// The range the subsamples spanned.
  ///
  /// What a crossing wait compares against.
  /// It's a range that is a little wider than a MinMax on the ms means
  /// would create, as each ms mean averages 20 subsamples.
  /// Empty when no sample was taken, as there's nothing to span.
  [[nodiscard]] std::optional<MinMax> ToMinMax() const;

  /// Subsample `k` of ms `n`, as the crossing and hold saw it.
  ///
  /// Only available if `kSubs` == true.
  /// `n` must be < `samples_cnt_`.
  template <bool S = kSubs, std::enable_if_t<S, int> = 0>
  [[nodiscard]] CleanedBright SubSample(uint32_t n, size_t k) const {
    return CleanedBright(subsamples_[n][k]);
  }

  // Data raw

  std::array<Sample, N> samples_;
  uint samples_cnt_{0};  /// How many samples are in sample array

  /// Lowest and highest subsample over every ms taken, so the baseline's
  /// ranges see the same troughs the wait does.
  /// The samples themselves keep only the ms reductions,
  /// not the subsample ranges.
  CleanedBright sub_min_{0};
  CleanedBright sub_max_{0};

  // Data derived

  /// The stream error that ended the array early, if one did.
  ///
  /// It can come after the crossing is confirmed, during the tail,
  /// and leave the latency good.
  std::optional<ReadsError> bright_fail_;

  /// Index of the sample the latency is read from: the ms whose window
  /// holds the crossing.
  ///
  /// Empty before a fill, and after one that placed no latency.
  std::optional<uint32_t> latency_idx_;
  /// Time of the `latency_idx_` sample; empty if no `latency_idx_`
  std::optional<impl::SpanMs> latency_;
  /// Why a fill placed no latency; set by every fill that places none.
  std::optional<LatencyFail> latency_fail_;

  /// Time the `B` goal line was crossed, interpolated between the
  /// straddling pair of subsamples, from the same reference as
  /// Sample::Time(); it needn't fall on a sample or a subsample.
  ///
  /// Empty exactly when a fill placed no latency.
  ///
  /// Microsecond resolution as some of that resolution can be captured.
  ///
  /// Use: Syncing to the monitor refresh interval.
  std::optional<impl::SpanUs> cross_us_;

 private:
  /// The largest subsample: the 12-bit ADC's top code, in subsample units
  static constexpr int32_t kSubSampleMax =
      0x0fff * static_cast<int32_t>(kSubSampleScale);
  static_assert(kSubSampleMax <= std::numeric_limits<uint16_t>::max(),
                "A subsample must fit the uint16_t it's kept in.");

  /// Every subsample of each ms, narrowed for storage, widened on read.
  ///
  /// Stored as uint16_t, as the largest subsample, 4,095 codes x 15, fits.
  std::array<std::array<uint16_t, kSubSamplesPerMs>, kSubs ? N : 0>
      subsamples_{};

  /// Forget an earlier fill: the count, the span, and the derived results.
  ///
  /// The samples past the count become stale, but nothing reads them.
  void Reset();

  /// Keep ms `n`'s window: its sample, and its subsamples' span folded
  /// into the array's
  void Store(uint32_t n, const MsWindow& window);
};

extern template class SampleArray<kSamplesSmall>;
extern template class SampleArray<kSamplesLarge, false>;
extern template class SampleArray<kSamplesLarge, true>;

/// Small SampleArray for short baseline measurements
using SampleArraySmall = SampleArray<kSamplesSmall>;
/// Large SampleArray for longer change over time traces,
/// keeping the subsamples when `kRecordSubSamples` is set
using SampleArrayLarge = SampleArray<kSamplesLarge, kRecordSubSamples>;

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_ARRAY_H_
