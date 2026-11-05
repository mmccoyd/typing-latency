// Fit the monitor's refresh period from observed `B` goal crossing times.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_FIT_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_FIT_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "data_types.h"
#include "refresh/lattice.h"

namespace typing_latency_tester {

/// Most crossings the fit takes, about 17 s of them.
///
/// Comparing all pairs grows with the square of this, so it stays fixed for
/// any length of test. The tracker re-anchors each pass, so a period error only
/// adds up over about 1.5 s, and this many pin the period well past that need.
constexpr size_t kMaxFitCrossings = 33;

/// Fewer crossings on the line than this leave nothing to fit.
constexpr size_t kMinFitCrossings = 6;

/// Farthest a crossing can sit from the line and still count as on it.
///
/// Clean crossings scatter tens of microseconds about the line. Backlight PWM
/// on a dimmed monitor can put a whole pass of them milliseconds early.
constexpr impl::MicrosecondsF kMaxFitOffLine{300.0};

/// Fewest crossings to adopt a fit from: the sync's set and three timed passes.
///
/// A standard error from fewer can read low by chance.
constexpr size_t kMinAdoptCrossings = 12;

/// Highest standard error of the period to adopt it at, in ppm.
///
/// A period error only adds up over about 1.5 s between anchor and press, so
/// 10 ppm is about 15 µs. It reads low when crossings wander slowly, so it's
/// a noise trigger, not a bound on the period's true error.
constexpr double kMaxAdoptSePpm = 10.0;

/// Farthest a fitted period can be from the selected one, in ppm, to adopt it.
///
/// That spans mode rounding, crystals, and 59.94 Hz with 60 selected.
/// Wanting more means the wrong Hz is selected.
constexpr double kMaxAdoptFromSelectedPpm = 1'500.0;

/// A line fit of a run's crossings to the monitor's refresh lattice.
struct RefreshFit {
  /// Fitted refresh period, on the device's clock.
  impl::MicrosecondsF period{0.0};
  /// Where the line sits at the latest crossing kept, a time on its lattice.
  impl::Microseconds line_end{0};
  /// Scatter of the kept crossings about the line.
  impl::MicrosecondsF resid_rms{0.0};
  /// Standard error of the period, from that scatter and the lever arm.
  impl::MicrosecondsF period_se{0.0};
  /// Frames between the first and last kept crossing, the lever arm.
  uint32_t frames{0};
  /// Crossings kept on the line.
  uint32_t used{0};

  /// Whether this fit is good enough to schedule presses on.
  [[nodiscard]] bool IsAdoptable(impl::MicrosecondsF selected_period) const;

  /// Log the fitted period, its rate, and how well the crossings support it.
  void LogObserved() const;
};

/// Fit the monitor's refresh period from a run's crossing times, in time order.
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
/// No fit when `count` is under `kMinFitCrossings` or over `kMaxFitCrossings`,
/// when the seed is unusable, when every crossing is on one frame,
/// or when under `kMinFitCrossings`, or no majority of `count`, stay on the
/// line.
/// The first crossing roots the count, so a first crossing far enough off
/// skips the rest and leaves no fit.
[[nodiscard]] std::optional<RefreshFit> FitRefresh(
    const impl::Microseconds* crossings, size_t count,
    impl::MicrosecondsF seed_period);

/// The latest crossings of a run, in time order, for the fit.
///
/// Once full, each new crossing drops the oldest, so the fit also follows slow
/// clock changes across a long test.
class CrossingWindow {
 public:
  /// Add a crossing, later than those before it.
  void Note(impl::Microseconds cross_at);

  /// Crossings held.
  [[nodiscard]] size_t Count() const { return count_; }

  /// Fit the crossings held; see `FitRefresh`.
  [[nodiscard]] std::optional<RefreshFit> Fit(
      impl::MicrosecondsF seed_period) const {
    return FitRefresh(crossings_.data(), count_, seed_period);
  }

 private:
  std::array<impl::Microseconds, kMaxFitCrossings> crossings_{};
  size_t count_{0};
};

/// Put the lattice on a fit of the window, if the fit is good enough.
///
/// Fits from `seed_period`, and judges the fit against `selected_period`.
/// Returns whether the lattice took the fit.
bool AdoptFit(RefreshLattice& lattice, const CrossingWindow& window,
              impl::MicrosecondsF seed_period,
              impl::MicrosecondsF selected_period);

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_FIT_H_
