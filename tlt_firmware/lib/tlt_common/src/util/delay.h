// Delay until the next sub interval of the monitor refresh interval.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_DELAY_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_DELAY_H_

#include "pal/board.h"
#include "system/chrono.h"

namespace typing_latency_tester {

/// Delay until the next sub interval of the monitor refresh interval.
///
/// This doesn't match the monitor interval start, but it does
/// uniformly cover the monitor refresh interval.
///
/// We don't know when the monitor refreshes,
/// so any interval start reference could be used.
/// This assumes the monitor refresh interval starts at the same time
/// as when we queue the first transition.
/// That is as valid as any other, for spanning the refresh interval,
/// and simplifies the code.
class SyncDelay {
 public:
  /// Save board and width of monitor intervals.
  SyncDelay(Board& board, uint monitor_refresh_hz, uint sub_intervals);

  /// Delay until the sub interval for starting the argument AB transition.
  ///
  /// Passing AB transition 0 sets the start time.
  /// Otherwise delays until the n'th sub_interval within the monitor refresh.
  void DelayUntil(unsigned int transition);

 private:
  /// Board for time and delay
  Board& board_;
  /// Refresh interval in microseconds
  const uint32_t monitor_interval_us_;
  /// Refresh interval divided by the number of ab we will do
  const uint32_t sub_interval_width_us_;
  /// Transition 0's start time stamp
  impl::Microseconds start_time_{impl::Microseconds(0)};
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_DELAY_H_
