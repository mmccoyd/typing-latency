// Delay until the next sub interval of the monitor refresh interval.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_DELAY_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_DELAY_H_

#include "data_types.h"
#include "pal/board.h"

namespace typing_latency_tester {

/// Delay until the next sub interval of the monitor refresh interval.
///
/// The goal is evenly spreading the AB first-key presses across the refresh
/// interval, in multiple passes.
/// An even spread helps to show what a uniform distribution of
/// key presses would look like, without a huge sample size.
/// Multiple passes avoids brief outliers clumping at one latency.
/// A small offset within the sub intervals added with each pass prevents
/// the sub intervals from each being a clump.
///
/// The caller sets the refresh start from an observed goal crossing, with
/// `SetStart`, and can move it during a run with `AdjustStart` as later
/// crossings show where the monitor's lattice actually sits.
///
/// For example, we might spread four AB transitions in each of five passes.
/// If we mark the sub intervals with 0 to 3, we have:
///
/// ```
///        0    1    2    3        pass 0
///         0    1    2    3       pass 1
///          0    1    2    3      pass 2
///           0    1    2    3     pass 3
///            0    1    2    3    pass 4
/// ```
///
/// To manage this we use:
///
/// -   time of a prior refresh interval start
/// -   current time
/// -   sub interval we want to target
/// -   current pass
///
/// The offsets are unsigned modular math on the 64-bit microsecond clock.
/// Overrunning `DelayUntil`'s compute budget clamps the extra delay to zero.
///
/// ## A time's offset within the interval
///
/// Knowing where some time is within the refresh interval just requires
/// the prior interval start and the new time-stamp.
///
/// With integer math (unsigned integer time stamps)
///
///     current_within = (new_time - start) % interval
///
/// With floating point
///
///     elapsed = new_time - start
///     elapsed_intervals = elapsed / refresh_width_us
///     interval_fraction = elapsed_intervals - int(elapsed_intervals)
///     current_within = floor(interval_fraction * refresh_width_us)
///
/// But using the modular version will drift if the refresh interval
/// isn't a whole number of microseconds,
/// as that small error will add up as the elapsed time gets large
///
/// ## Target time within interval
///
/// These depend just on the interval and pass,
/// and can be precalculated as a table.
///
/// Integer
///
///     target = sub * sub_width + pass * pass_offset
///
/// Floating point
///
///     target = floor(sub * sub_width_f + pass * pass_offset_f)
///
///
/// ## Delay
///
/// Delay is just the difference, modulo the interval width.
///
///     delay = (target - current + interval_width) % interval_width
///
/// ## Examples
///
/// Using modular math, 100 Hz refresh, 10 sub intervals, and four passes,
///     gives
///     a refresh interval of 10,000 us, sub intervals of 1,000 us,
///     and a pass offset of 250 us.
///
/// -   At 3,000 us, set SetStart() stores the interval start time stamp.
/// -   At 3,000 us, delay(pass: 0, sub: 0) then gives
///     -   current 0
///     -   target 0
///     -   delay 0
///     -   final 3,000
/// -   At 3,600 us, delay(pass: 0, sub: 1) gives
///     -   current 600 = (3,600 - 3,000 + 10,000) % 10,000
///     -   target 1,000 = sub:1 * 1,000 + pass:0 * 250
///     -   delay 400 = (1,000 - 600 + 10,000) % 10,000
///     -   final 4,000
/// -   At 5,600 us, delay(pass: 0, sub: 1) gives
///     -   current 2,600
///     -   target 1,000
///     -   delay 8,400 = (1,000 - 2,600 + 10,000) % 10,000
///     -   final 14,000
///
/// The implementation uses double, not integer, math to avoid drift.
/// Refresh intervals whose length includes a fractional microsecond
/// would cause drift between reality and an integer microsecond view of it.
///
/// Having a separate SetStart() means that DelayUntil(0, 0) will delay most of
/// the refresh interval, but this way DelayUntil() can be a const method with
/// the same behavior regardless of the sub interval and pass.
class RefreshDelay {
 public:
  /// Save board and init sub interval widths.
  RefreshDelay(Board& board, double refresh_interval_us, size_t passes,
               size_t sub_intervals);

  /// Sets the assumed monitor refresh interval start time to now.
  void SetStart() { start_time_ = board_.micros(); }

  /// Sets the assumed monitor refresh interval start time to time.
  void SetStart(impl::Microseconds start) { start_time_ = start; };

  /// Moves the refresh start by a signed amount of microseconds.
  ///
  /// The start is a phase on the refresh lattice, so a move of less than a
  /// frame either way re-anchors the lattice, and `DelayUntil`'s targets
  /// follow it. Rounded to a whole microsecond.
  void AdjustStart(double delta_us);

  /// Returns argument offset within the monitor refresh interval.
  [[nodiscard]] impl::Microseconds OffsetOf(impl::Microseconds time) const;

  /// Returns argument's signed offset from the nearest refresh start.
  ///
  /// In (-width/2, width/2] microseconds; zero sits on the lattice.
  [[nodiscard]] double ResidualOf(impl::Microseconds time) const;

  /// Delays until the pass and sub interval within the monitor refresh.
  ///
  /// Returns target offset within the refresh interval.
  [[nodiscard]] impl::Microseconds DelayUntil(size_t pass, size_t sub) const;

  // For testing and logging

  /// Returns the pass and sub interval's target offset within the refresh.
  [[nodiscard]] impl::Microseconds OffsetTarget(size_t pass, size_t sub) const;

  /// Return the start time, for logging.
  [[nodiscard]] impl::Microseconds GetStartTime() const { return start_time_; }

 private:
  [[nodiscard]] double OffsetOfDouble(impl::Microseconds time) const;
  [[nodiscard]] double OffsetTargetDouble(size_t pass, size_t sub) const;

  /// Board for time and delay
  Board& board_;

  /// Refresh interval width, assumed
  const double refresh_width_us_;
  /// Refresh sub interval width
  const double sub_interval_width_us_;
  /// Pass offset within sub interval
  const double offset_width_us_;

  /// Refresh interval start the targets are measured from; moves with
  /// `AdjustStart`.
  impl::Microseconds start_time_{0_us};
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_DELAY_H_
