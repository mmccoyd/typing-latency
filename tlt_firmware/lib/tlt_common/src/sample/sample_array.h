// Series of Samples, one per millisecond of the sensor stream.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_ARRAY_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_ARRAY_H_

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <utility>

#include "config.h"
#include "data_types.h"
#include "pal/board.h"
#include "sample/latency.h"
#include "sample/ms_window.h"
#include "sample/sample.h"
#include "sample/util.h"

namespace typing_latency_tester {

/// Size of SampleArraySmall.
constexpr std::size_t kSamplesSmall = 20;
/// Size of SampleArrayLarge.
constexpr std::size_t kSamplesLarge = 600;
static_assert(
    std::in_range<impl::OffsetUs::rep>(uint64_t{kSamplesLarge} * 1'000),
    "Every ms of the array must fit the offset, in μs, from its reference.");

/// Array of Samples, 1 ms apart, each reduced from the stream's ms window.
///
/// The window is centered on the sample's time:
/// sample `n` is ms `n` from the reference.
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
  /// Constructs empty.
  SampleArray() = default;

  /// Constructs by sampling from the reference until `finished` says so.
  ///
  /// Stops sampling if the array is full.
  SampleArray(Board& board,
              impl::Microseconds reference,  // reference start microseconds
              const std::function<bool(RawBright brightness)>&
                  finished);  // tells when to stop sampling

  /// Constructs by sampling n times, from now.
  SampleArray(Board& board, size_t n);

  /// Samples brightness until the goal is met and held, plus a tail.
  ///
  /// The goal is held once the brightness has stayed at or past it,
  /// as `CrossingTracker` confirms among the subsamples.
  /// The `B` goal line target is in the subsamples' unit,
  /// as `Baseline` makes it.
  ///
  /// Replaces whatever an earlier fill left, so one array can be reused
  /// across transitions.
  ///
  /// The resulting `latency_.idx` is the ms whose window holds the goal
  /// crossing, interpolated between the run's first subsample and the one
  /// before it: the nearest ms to the crossing, as windows are centered.
  /// A run starting a window can place the crossing in the window before,
  /// so the latency can be one less than the run's starting ms.
  ///
  /// Sampling continues `kSamplingTailAfterHold` ms past the ms the hold
  /// check completes in.
  /// The subsamples control how much is sampled, as the hold counts them.
  /// A run starting partway into its ms completes partway into a later ms,
  /// and the tail follows that later ms.
  ///
  /// A fill that places no crossing after the press sets `latency_.fail`.
  /// But a `LatencyFail::kNeverCrossed` keeps a span of the last Sample.
  ///
  /// ## Examples
  ///
  /// A coarser sampling is used for illustration:
  /// 5 subsamples per ms, `kBGoalHold` = 3 ms,
  /// and `kSamplingTailAfterHold` = 2 ms;
  /// `A` is used for short of the goal; `B` for at or past it.
  ///
  /// If the run starts at ms 2's second subsample, the crossing lies
  /// between its first two subsamples, so `latency_.idx` is 2;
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
            impl::Microseconds reference,  // reference start microseconds
            CleanedBright brightness_tgt, Direction direction);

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
  [[nodiscard]] constexpr CleanedBright SubSample(uint32_t n, size_t k) const
    requires kSubs
  {  // NOLINT(whitespace/braces): cpplint misreads a requires clause
    return CleanedBright(subsamples_[n][k]);
  }

  // Result

  /// Returns the Latency of the samples.
  [[nodiscard]] constexpr Latency const& latency() const { return latency_; }

  // Data raw

  std::array<Sample, N> samples_;
  size_t samples_cnt_{0};  // How many samples are in sample array

  /// Lowest and highest subsample over every ms taken.
  ///
  /// With them the baseline's ranges see the same troughs the wait does.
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

 private:
  /// Every subsample of each ms, narrowed for storage, widened on read.
  ///
  /// Stored as uint16_t, as the largest subsample, 4,095 codes x 15, fits.
  std::array<std::array<uint16_t, kSubSamplesPerMs>, kSubs ? N : 0>
      subsamples_{};
  // Assert that all subsamples fit.
  static_assert(std::in_range<uint16_t>(0x0fff * kSubSampleScale),
                "A subsample must fit the uint16_t it's kept in.");

  /// The Latency of the fill.
  Latency latency_;

  /// Forgets an earlier fill: the count, the span, and the derived results.
  ///
  /// The samples past the count become stale, but nothing reads them.
  void Reset();

  /// Keeps ms `n`'s sample, and folds its subsamples' span into the array's.
  void Store(uint32_t n, const MsWindow& window);
};

extern template class SampleArray<kSamplesSmall>;
extern template class SampleArray<kSamplesLarge, false>;
extern template class SampleArray<kSamplesLarge, true>;

/// Small SampleArray for short baseline measurements.
using SampleArraySmall = SampleArray<kSamplesSmall>;
/// Large SampleArray for longer change over time traces.
///
/// Keeps the subsamples when `kRecordSubSamples` is set.
using SampleArrayLarge = SampleArray<kSamplesLarge, kRecordSubSamples>;

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_SAMPLE_ARRAY_H_
