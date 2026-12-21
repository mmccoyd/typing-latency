// Latency of a series of Samples.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_LATENCY_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_LATENCY_H_

#include <cstdint>
#include <optional>
#include <string_view>

#include "data_types.h"

namespace typing_latency_tester {

/// Why a Latency has an empty `span` or `cross_us`.
///
/// The wire's `latency_fail_reason`.
///
/// The wire also has `no_goal`, for sampling without a goal;
/// this firmware stops the run instead, so it has no such case.
enum class LatencyFail : uint8_t {
  /// The crossing wasn't caused by this press.
  ///
  /// The brightness was at or past the goal when sampling began,
  /// or crossed it before the press.
  kMetAtStart,
  /// The stream ended the array early, with no crossing confirmed.
  ///
  /// It ended before the array was full; `SampleArray::bright_fail_` says why.
  kSamplingFailed,
  /// The array filled without the brightness reaching the goal to stay.
  kNeverCrossed,
};

/// The wire's `latency_fail_reason` value, shared by `ab` and `end`.
[[nodiscard]] constexpr std::string_view WireName(LatencyFail fail) {
  switch (fail) {
    using enum LatencyFail;
    case kMetAtStart:
      return "met_at_start";
    case kSamplingFailed:
      return "sampling_failed";
    case kNeverCrossed:
      return "never_crossed";
  }
  return "sampling_failed";  // unreachable with a valid enum
}

/// Latency result for a series of Samples.
///
/// All the fields are empty before a fill or after a `Reset`.
///
/// `idx` and `span` are empty or set together.
/// They're empty before a fill, and after a `fail` of `kMetAtStart`
/// or `kSamplingFailed`.
/// A `fail` of `kNeverCrossed` sets them to
/// the `SampleArray`'s last `Sample`, as a floor of the latency.
///
/// `cross_us` is set exactly when `idx` is set with an empty fail.
///
/// `fail` is set if any of the `LatencyFail` reasons occurs.
struct Latency {
  /// Index of the sample the latency is read from.
  ///
  /// It's the crossing's ms window, or the last ms for `kNeverCrossed`.
  std::optional<uint32_t> idx;

  /// Time of the `idx` sample.
  std::optional<impl::SpanMs> span;

  /// Why a fill placed no `cross_us`.
  std::optional<LatencyFail> fail;

  /// Time the `B` goal line was crossed, from `Sample::time()`'s reference.
  ///
  /// Interpolated between the straddling pair of subsamples,
  /// so it needn't fall on a sample or a subsample.
  ///
  /// Microsecond resolution as some of that resolution can be captured.
  ///
  /// Use: Syncing to the monitor refresh interval.
  std::optional<impl::SpanUs> cross_us;

  /// Resets to starting no-latency values.
  constexpr void Reset() {
    idx.reset();
    span.reset();
    fail.reset();
    cross_us.reset();
  }
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_LATENCY_H_
