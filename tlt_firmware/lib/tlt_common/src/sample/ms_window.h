// One millisecond of the sensor stream, reduced.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT
//
// The reduction gives the ms's `Sample` for the report,
// and the subsamples the crossing is placed among.

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_MS_WINDOW_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_MS_WINDOW_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <utility>

#include "data_types.h"
#include "pal/board.h"
#include "sample/sample.h"

// The millisecond window
//
// Millisecond `n` from a reference is the reads in [n − 0.5, n + 0.5) ms
// from it, so its timestamp and the period it represents agree.
// Half-open, as `CopyReads` takes the read at the start and the 499 after
// it, so consecutive windows tile the stream.
// The first half of ms 0 precedes the reference,
// so subsample times from it are signed.
//
// Two reductions run over the window's 500 reads, in one pass each:
//
// -   Per ms, the median and MAD of all the reads, by a histogram over the
//     4,096 codes, for the report's `Sample`.
//     The MAD is around that raw-read median and reports the sensor noise.
// -   Per subsample of 25 reads, a trimmed mean for the crossing: the sum
//     of the middle `kSubSampleScale` reads by rank, the rest trimmed.
//     A wild read lands in the trim where it would pull a mean, and the sum
//     keeps the sub-code bits a median of whole codes gives up.
//     The sum isn't divided; its unit is `1 / kSubSampleScale` code, as a
//     `CleanedBright`, so the goal is scaled to it once instead.
//
// The `Sample`'s mean comes from the subsamples, not the raw reads, so it
// keeps their trim: the mean of the ms's subsamples, in their unit, so it
// compares with them and the goal. Only the report rounds it to codes.
//
// A read the ADC flagged, bit 15, is left out of both; its slot still
// counts in time. In a subsample, the trim absorbs the flagged slots: the
// middle count is fixed and the trim is what's left of the kept reads, so
// the unit holds exactly, and robustness shrinks as flags accumulate rather
// than resolution. Nothing is kept per read.

namespace typing_latency_tester {

/// Reads in the 1 ms window, how fast the ADC is read.
constexpr size_t kReadsPerMs = 1'000 / kReadPeriod.count();
static_assert(std::in_range<uint16_t>(kReadsPerMs),
              "A count of the window's reads must fit a uint16_t.");
/// Reads per subsample, how many reads are processed together.
constexpr size_t kSubSampleReads = 25;
/// Subsamples per ms.
constexpr size_t kSubSamplesPerMs = kReadsPerMs / kSubSampleReads;
static_assert(kReadsPerMs % kSubSampleReads == 0,
              "Subsamples must tile the ms window.");

/// Reads trimmed off each end of a subsample, by rank, when none is flagged.
///
/// The captures never showed more than 3 tail reads on a side.
constexpr size_t kSubSampleTrim = 5;
/// Reads summed for a subsample, the middle by rank.
///
/// So also the units of `CleanedBright` per code in a subsample.
constexpr size_t kSubSampleScale = kSubSampleReads - 2 * kSubSampleTrim;
static_assert(kSubSampleScale > 0, "The trim must leave reads to sum.");

/// A subsample's unit from a brightness in codes.
[[nodiscard]] constexpr CleanedBright SubSampleFromCodes(RawBright codes) {
  return CleanedBright::FromCodes(codes, static_cast<int32_t>(kSubSampleScale));
}

/// Returns whole codes from a brightness in the subsample's unit.
///
/// Rounded half up, for the wire: a cleaned brightness is never negative.
[[nodiscard]] constexpr RawBright CodesFromSubSample(CleanedBright sub) {
  constexpr auto kScale = static_cast<int32_t>(kSubSampleScale);
  return RawBright{(sub.value() + kScale / 2) / kScale};
}

/// One ms of the stream, reduced.
struct MsWindow {
  /// The sample from reads centered on its timestamp from the reference.
  Sample sample;
  /// The subsamples the crossing is placed between; not reported.
  ///
  /// In units of `1 / kSubSampleScale` code.
  std::array<CleanedBright, kSubSamplesPerMs> sub_samples;
  /// How many reads the ADC flagged, left out of every reduction.
  uint16_t flagged;
};

/// Reduces a window's reads, stamped `time`: the pure part, for tests.
///
/// A subsample with fewer than `kSubSampleScale` reads unflagged, mostly
/// broken, takes the ms median in its unit, so it can't fake a crossing.
[[nodiscard]] MsWindow Reduce(const std::array<uint16_t, kReadsPerMs>& reads,
                              impl::SpanUs time);

// `Reduce`'s two halves, apart so the boot report can time each

/// The ms's raw median and MAD over its unflagged reads, by the histogram.
///
/// Also how many reads it counted; zeros if none.
struct MsStats {
  RawBright median{0};
  RawBright mad{0};
  uint16_t counted{0};
};
[[nodiscard]] MsStats MedianMad(const std::array<uint16_t, kReadsPerMs>& reads);

/// Returns the ms's subsamples, each the trimmed mean of its 25 reads.
///
/// A subsample that's mostly flagged is `fallback`.
[[nodiscard]] std::array<CleanedBright, kSubSamplesPerMs> SubSamples(
    const std::array<uint16_t, kReadsPerMs>& reads, RawBright fallback);

/// Reduces ms `n` of `reference`, blocking until its reads have landed.
///
/// The reference must be at least half a ms into the stream, as a press
/// timestamp is. An error is the stream's: see `ReadsError`.
[[nodiscard]] std::expected<MsWindow, ReadsError> ReduceMs(
    Board& board, impl::Microseconds reference, uint32_t n);

/// Center time of subsample `k` of ms `n`, in µs from the reference.
///
/// The block's center: the reads that make the trimmed mean are picked by
/// rank, which the noise sets, so their positions carry no information.
[[nodiscard]] constexpr impl::OffsetUs SubSampleCenterUs(uint32_t n, size_t k) {
  constexpr impl::OffsetUs kOneMs{1'000};
  constexpr impl::OffsetUs kSubSampleUs{
      static_cast<int32_t>(kSubSampleReads * kReadPeriod.count())};

  // Ms n's window is centered on its timestamp, so it opens half a ms before.
  // n indexes a sample array, whose size `sample_array.h` checks against
  // the offset's range.
  const impl::OffsetUs ms_stamp_us = kOneMs * static_cast<int32_t>(n);
  const impl::OffsetUs window_start_us = ms_stamp_us - kOneMs / 2;

  // Subsample k opens k blocks in; its center is half a block further.
  // k is under kSubSamplesPerMs, which the check on kReadsPerMs bounds,
  // so the cast only makes it signed.
  const impl::OffsetUs sub_start_us =
      window_start_us + static_cast<int32_t>(k) * kSubSampleUs;
  return sub_start_us + kSubSampleUs / 2;
}

/// The offset is before ms 0's window, < −500 µs, so no window holds it.
struct BeforeFirstWindow {};

/// Returns the index of the ms whose window holds `offset_us`.
///
/// The inverse of `SubSampleCenterUs`.
/// Windows are centered on their ms, so this is the offset rounded to the
/// nearest ms, half up; the `latency_ms` of a crossing.
[[nodiscard]] constexpr std::expected<uint32_t, BeforeFirstWindow> WindowIdxOf(
    impl::OffsetUs offset_us) {
  constexpr impl::OffsetUs kOneMs{1'000};
  // Shift the window start onto the ms boundary, then count whole ms
  const impl::OffsetUs from_window_0 = offset_us + kOneMs / 2;
  if (from_window_0 < impl::OffsetUs::zero()) {
    return std::unexpected(BeforeFirstWindow{});
  }
  // Non-negative by the check above, so the cast holds
  return static_cast<uint32_t>(from_window_0 / kOneMs);
}

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_MS_WINDOW_H_
