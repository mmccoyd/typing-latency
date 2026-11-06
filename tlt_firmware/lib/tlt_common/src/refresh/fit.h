// A fit of the monitor's refresh period, and whether it's good enough to use.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_FIT_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_FIT_H_

#include <cstddef>
#include <cstdint>

#include "data_types.h"

namespace typing_latency_tester {

class RefreshLattice;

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

/// Put the lattice on the fit, if the fit is good enough.
///
/// Judges the fit against `selected_period`. Returns whether the lattice took
/// it, which it won't with tracking off.
bool AdoptFit(RefreshLattice& lattice, const RefreshFit& fit,
              impl::MicrosecondsF selected_period);

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_FIT_H_
