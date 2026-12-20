// Place the goal crossing between two brightness points, by integer math.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_INTERPOLATE_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_INTERPOLATE_H_

#include <algorithm>
#include <cstdint>

#include "data_types.h"

namespace typing_latency_tester {

/// A brightness at a time: one end of the pair straddling a crossing.
///
/// Time is μs from a reference, signed, since a subsample can precede it.
/// `B` is the brightness type, `RawBright` for 1 ms samples in codes or
/// `CleanedBright` for subsamples; a pair and its target share one.
template <typename B>
struct BrightnessAt {
  impl::OffsetUs time_us;
  B bright;
};

/// Returns the time the goal was crossed, interpolated between two points.
///
/// `prior` is short of the goal, and `at` is at or past it.
///
/// Off-spec input clamps: a target outside the pair's brightness span
/// lands on an end, and no change across the pair returns `at`'s time.
///
/// Use: the crossing time syncs the monitor refresh lattice.
///
/// The math is the same in any consistent unit, so the brightness type is
/// generic; the product below holds at a `CleanedBright` scale too.
template <typename B>
[[nodiscard]] constexpr impl::OffsetUs InterpolateCross(BrightnessAt<B> prior,
                                                        BrightnessAt<B> at,
                                                        B target) {
  // Brightness change in span. If no change in span, return the at time
  int32_t bright_change = (at.bright - prior.bright).value();
  if (bright_change == 0) {
    return at.time_us;  // a valid cheap result for off-spec input
  }
  // Brightness change until the goal is reached, for the numerator below.
  // If brightness change was decreasing, flip both signs
  // so they're both non-negative.
  // Integer math, so the Rust port doesn't inherit soft f64 division.
  int32_t til_goal = (target - prior.bright).value();
  if (bright_change < 0) {
    bright_change = -bright_change;
    til_goal = -til_goal;
  }
  // Clamp off-spec input to [0, bright_change], the integer form of [0, 1]
  til_goal = std::clamp(til_goal, int32_t{0}, bright_change);
  // Return prior + span * fraction, in integers to skip soft float.
  // Doing time_span * (til_goal / bright_change)
  // but as (time_span * til_goal) / bright_change.
  // Span is at most a few ms and brightness is 12 bits, times a scale of
  // tens at most, so the product stays far below 64 bits. Division floors.
  const int64_t time_span = (at.time_us - prior.time_us).count();
  const int64_t into_span = (time_span * til_goal) / bright_change;
  // The clamp keeps into_span within [0, time_span], so it fits the offset
  return prior.time_us + impl::OffsetUs{static_cast<int32_t>(into_span)};
}

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_INTERPOLATE_H_
