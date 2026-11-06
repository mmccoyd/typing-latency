// The monitor's refresh lattice: its period, and a phase tracked from
// observed `B` goal crossings.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_LATTICE_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_LATTICE_H_

#include <cstddef>
#include <optional>

#include "data_types.h"

namespace typing_latency_tester {

/// Widest spread of a pass's crossing residuals that still reads as
/// on-lattice.
///
/// Real crossings scatter about 200 µs RMS about the lattice. A wrong Hz
/// selection spreads them across the whole frame.
constexpr impl::MicrosecondsF kLatticeMaxSpread{1000.0};

/// Fraction of a pass's mean residual the phase moves by each pass.
///
/// Set to the full residual, as the measured crossing has little jitter.
constexpr double kLatticeTrackGain = 1.0;

/// The monitor refresh interval, on the device's clock.
///
/// A lattice with the refresh period in use (Period),
/// and a phase (StartTime).
/// The StartTime is the device-clock time
/// when one of the monitor's refresh interval starts was observed.
/// Other times are measured against it,
/// as an offset within the interval or a signed
/// residual from the nearest lattice point,
/// and `RefreshDelay` schedules presses onto it.
///
/// The user selects the period, or a fit from an earlier test starts it,
/// and a fit of the crossings can replace it with `Adopt`, which moves the
/// phase with it.
///
/// The phase comes from the sensor:
/// the caller seeds it with `SetStart` from one observed crossing,
/// then feeds crossings to `NoteCrossing` and
/// calls `EndPass` to let a pass's crossings move the phase.
///
/// ## A time's offset within the interval
///
/// Knowing where some time is within the refresh interval just requires
/// a prior interval start and the new time-stamp.
///
/// With integer math (unsigned integer time stamps)
///
///     current_within = (new_time - start) % interval
///
/// With floating point
///
///     current_within = fmod(new_time - start, refresh_period_us)
///
/// But the integer version will drift if the refresh interval isn't a whole
/// number of microseconds, as that small error adds up as the elapsed time
/// gets large. `fmod` on doubles is exact, so the implementation uses it,
/// on `MicrosecondsF`, the fractional duration alias.
///
/// A time sitting on a lattice point can read as a hair under the period
/// rather than zero, as the double for a fractional period is itself off by
/// a hair. The rounded offset treats that as zero; the residual folds it
/// negative on its own.
///
/// ## Tracking the phase
///
/// The interval start can be updated during a test to
/// refine the initial single-crossing seed and to follow the
/// refresh lattice as the tester and GPU clocks drift apart.
/// This is done by accumulating the signed residual
/// of each `B` goal crossing within a pass
/// and using that to adjust the StartTime between passes.
///
/// A pass's crossings are judged by their spread. A tight set is on the
/// lattice, and its mean residual is how far the phase is off. A wide set
/// isn't trusted: a wrong Hz selection scatters crossings across the frame,
/// and so does a set straddling the half-frame mark, where the signs
/// disagree. A single crossing has no spread to judge by.
///
/// The accumulation within a pass is a running sum and range.
class RefreshLattice {
 public:
  /// Construct, saving the period; the phase waits for `SetStart`.
  ///
  /// With `track` false, crossings are noted but never move the phase,
  /// and the period stays as given.
  explicit RefreshLattice(impl::MicrosecondsF period, bool track = true)
      : period_(period), track_(track) {}

  // Phase

  /// Sets the refresh start to an observed time on the lattice.
  void SetStart(impl::Microseconds start) { start_ = start; }

  /// Moves the refresh start by a signed amount of microseconds.
  ///
  /// The start is a phase on the lattice, so a move of less than a frame
  /// either way re-anchors the lattice. Rounded to a whole microsecond.
  void AdjustStart(impl::MicrosecondsF delta);

  /// Replaces the period, and the start with a recent time on the new lattice.
  ///
  /// The two move together: offsets count whole periods from the start, so a
  /// new period against an old start would shift the phase by the difference
  /// in period times the frames between them.
  ///
  /// Returns whether it did; with tracking off the lattice stays as given.
  [[nodiscard]] bool Adopt(impl::MicrosecondsF period,
                           impl::Microseconds start);

  // Track

  /// Add a `B` goal crossing to the current pass's set.
  void NoteCrossing(impl::Microseconds cross_at);

  /// End the pass: moves the start by the gain times the set's mean
  /// residual, when the set has at least two crossings and they agree.
  ///
  /// Returns the move made, if any. Clears the set either way.
  std::optional<impl::MicrosecondsF> EndPass();

  // Const results about the lattice

  /// The refresh start, for logging and scheduling.
  [[nodiscard]] impl::Microseconds StartTime() const { return start_; }

  /// The refresh period.
  [[nodiscard]] impl::MicrosecondsF Period() const { return period_; }

  /// Returns argument's offset within the refresh interval, unrounded.
  [[nodiscard]] impl::MicrosecondsF OffsetOfMicroF(
      impl::Microseconds time) const;

  /// Returns argument's offset within the refresh interval.
  [[nodiscard]] impl::Microseconds OffsetOf(impl::Microseconds time) const;

  /// Returns argument's signed offset from the nearest refresh start.
  ///
  /// In (-period/2, period/2] microseconds; zero sits on the lattice.
  [[nodiscard]] impl::MicrosecondsF ResidualOf(impl::Microseconds time) const;

 private:
  /// Refresh period, selected then fitted.
  impl::MicrosecondsF period_;
  /// Whether `EndPass` moves the phase.
  const bool track_;
  /// Refresh start the offsets are measured from: the lattice phase.
  impl::Microseconds start_{0_us};

  // The current pass's crossing residuals, as a running sum and range
  size_t count_{0};
  impl::MicrosecondsF sum_{0.0};
  impl::MicrosecondsF low_{0.0};
  impl::MicrosecondsF high_{0.0};
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_LATTICE_H_
