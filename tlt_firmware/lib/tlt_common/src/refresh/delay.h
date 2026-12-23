// Delay until the next subinterval of the monitor refresh interval.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_DELAY_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_DELAY_H_

#include <cstddef>

#include "data_types.h"
#include "pal/board.h"
#include "refresh/lattice.h"

namespace typing_latency_tester {

/// Delay until the next subinterval of the monitor refresh interval.
///
/// The goal is evenly spreading the AB first-key presses across the refresh
/// interval, in multiple passes.
/// An even spread helps to show what a uniform distribution of
/// key presses would look like, without a huge sample size.
/// Using multiple passes avoids brief outliers clumping at one latency.
/// A small offset within the subintervals added with each pass prevents
/// the subintervals from each being a clump.
///
/// The refresh interval itself, its period and where it starts, is the
/// `RefreshLattice` this schedules onto. The caller seeds and tracks the
/// lattice's start and fits its period, and the targets here follow them.
///
/// For example, we might spread four AB transitions in each of five passes.
/// If we mark the subintervals with 0 to 3, we have:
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
/// -   the lattice: a prior refresh interval start, and the refresh period
/// -   current time
/// -   subinterval we want to target
/// -   current pass
///
/// Offsets come from the lattice, as fmod on the 64-bit microsecond clock.
/// Overrunning `DelayUntil`'s compute budget clamps the extra delay to zero.
///
/// ## Target time within interval
///
/// These depend just on the interval and pass.
///
/// Integer
///
///     target = sub * sub_width + pass * pass_offset
///
/// Floating point
///
///     target = round(sub * sub_width_f + pass * pass_offset_f)
///
///
/// ## Delay
///
/// Delay is just the difference, modulo the refresh period.
///
///     delay = (target - current + period) % period
///
/// ## Examples
///
/// Using modular math, 100 Hz refresh, 10 subintervals, and four passes,
///     gives
///     a refresh interval of 10,000 μs, subintervals of 1,000 μs,
///     and a pass offset of 250 μs.
///
/// -   At 3,000 μs, the lattice start is set to that time stamp.
/// -   At 3,000 μs, delay(pass: 0, sub: 0) then gives
///     -   current 0
///     -   target 0
///     -   delay 0
///     -   final 3,000
/// -   At 3,600 μs, delay(pass: 0, sub: 1) gives
///     -   current 600 = (3,600 - 3,000 + 10,000) % 10,000
///     -   target 1,000 = sub:1 * 1,000 + pass:0 * 250
///     -   delay 400 = (1,000 - 600 + 10,000) % 10,000
///     -   final 4,000
/// -   At 5,600 μs, delay(pass: 0, sub: 1) gives
///     -   current 2,600
///     -   target 1,000
///     -   delay 8,400 = (1,000 - 2,600 + 10,000) % 10,000
///     -   final 14,000
///
/// The implementation uses fractional `MicrosecondsF`, not integer, math,
/// matching the lattice's offsets. See `RefreshLattice` for why integer math
/// would drift.
///
/// The lattice start is set separately,
/// so `DelayUntil(0, 0)` will delay most of the refresh interval,
/// but this way `DelayUntil()` can be a const method
/// with the same behavior regardless of the subinterval and pass.
class RefreshDelay {
 public:
  /// Constructs by saving board, lattice, and how to divide the interval.
  RefreshDelay(Board& board, const RefreshLattice& lattice, size_t passes,
               size_t sub_intervals);

  /// Delays until the pass and subinterval within the monitor refresh.
  ///
  /// Returns target offset within the refresh interval.
  [[nodiscard]] impl::SpanUs DelayUntil(size_t pass, size_t sub) const;

  // For testing and logging

  /// Returns the pass and subinterval's target offset within the refresh.
  [[nodiscard]] impl::SpanUs OffsetTarget(size_t pass, size_t sub) const;

 private:
  [[nodiscard]] impl::MicrosecondsF OffsetTargetMicroF(size_t pass,
                                                       size_t sub) const;

  /// Board for time and delay.
  Board& board_;
  /// The refresh interval scheduled onto.
  ///
  /// Its start and period may move under us.
  const RefreshLattice& lattice_;

  /// Passes dividing a subinterval.
  const size_t passes_;
  /// Subintervals dividing the refresh interval.
  const size_t sub_intervals_;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_DELAY_H_
