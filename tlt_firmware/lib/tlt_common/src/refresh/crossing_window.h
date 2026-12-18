// The latest `B` goal crossings, and the line fit of them.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_CROSSING_WINDOW_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_CROSSING_WINDOW_H_

#include <array>
#include <cstddef>
#include <optional>
#include <span>

#include "data_types.h"
#include "refresh/fit.h"

namespace typing_latency_tester {

/// Fewer crossings on the line than this leave nothing to fit.
constexpr size_t kMinFitCrossings = 6;

/// Most crossings the fit takes, about 17 s of them.
///
/// Comparing all pairs grows with the square of this, so it stays fixed for
/// any length of test.
/// The `RefreshModel` re-anchors its lattice each pass, so a period error only
/// adds up over about 1.5 s, and this many pin the period well past that need.
/// Sized for three subintervals per pass, the sync's set and 10 timed passes,
/// at about half a second a transition for the 17 s.
constexpr size_t kMaxFitCrossings = 33;

/// Farthest a crossing can sit from the line and still count as on it.
///
/// Clean crossings scatter tens of microseconds about the line. Backlight PWM
/// on a dimmed monitor can put a whole pass of them milliseconds early.
constexpr impl::MicrosecondsF kMaxFitOffLine{300.0};

/// Fits the monitor's refresh period from a run's crossing times.
///
/// The times are in time order.
///
/// Each brightness `B` goal level is crossed a fixed time after the monitor
/// starts painting the new frame, and it only starts painting on a refresh
/// boundary, for a fixed-rate monitor. So each crossing lands on the lattice:
///
///     crossing = offset + frame * period
///
/// Before the refresh everything is variable: USB poll, editor, compositor,
/// and GPU render. The frame count absorbs that, as a keystroke that misses
/// a frame deadline just appears at the next frame.
///
/// ## Counting frames
///
/// Each crossing's frame count comes from its gap to the last kept crossing,
/// rounded at `seed_period`, so the seed's error only adds up over one gap.
/// At about 30 frames a gap, ±1,500 ppm is about 0.05 of a frame,
/// so one count at the seed holds for any run length, without refitting.
/// A gap that doesn't round cleanly skips its crossing, since counting
/// through it would step every later count and read as a change of slope.
///
/// ## Fitting the line
///
/// A crossing can round cleanly and still be off the line:
/// 4 ms early is only 0.24 of a frame at 60 Hz.
/// A least squares line gets pulled toward a pass of those,
/// enough to make the good crossings look off instead.
/// So the median of the slopes between all pairs of crossings, and the median
/// intercept at that slope, choose the crossings on the line,
/// and a least squares fit of just those gives the result.
///
/// ## Returns
///
/// No fit when the crossings are fewer than `kMinFitCrossings` or more than
/// `kMaxFitCrossings`, when the seed is unusable, when every crossing is on
/// one frame, or when the crossings left on the line are fewer than
/// `kMinFitCrossings` or not a majority of those given.
/// The first crossing roots the count, so a first crossing far enough off
/// skips the rest and leaves no fit.
[[nodiscard]] std::optional<RefreshFit> FitCrossings(
    std::span<const impl::Microseconds> crossings,
    impl::MicrosecondsF seed_period);

/// The latest crossings of a run, in time order, for the fit.
///
/// Once full, each new crossing drops the oldest, so the fit also follows slow
/// clock changes across a long test.
class CrossingWindow {
 public:
  /// Adds a crossing, later than those before it.
  void Note(impl::Microseconds cross_at);

  /// Crossings held.
  [[nodiscard]] constexpr size_t count() const { return count_; }

  /// Fits the crossings held; see `FitCrossings`.
  [[nodiscard]] std::optional<RefreshFit> Fit(
      impl::MicrosecondsF seed_period) const {
    return FitCrossings(std::span(crossings_).first(count_), seed_period);
  }

 private:
  std::array<impl::Microseconds, kMaxFitCrossings> crossings_{};
  size_t count_{0};
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_CROSSING_WINDOW_H_
