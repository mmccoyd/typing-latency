// Divide monitor refresh interval into sub intervals and delay until desired.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_DELAY_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_DELAY_H_

#include "system/chrono.h"

namespace typing_latency_tester {

/// Divide monitor refresh into sub intervals and delay until the desired one.
///
/// Doesn't sync with monitor, but uniformly covers its refresh interval.
///
/// Gets
/// -  Assumed monitor refresh interval from config kMonitorRefreshHz.
/// -  Number of sub intervals (trials of AB transitions) from constructor
class SyncDelay {
 public:
  /// Save sub intervals to use.
  explicit SyncDelay(uint sub_intervals);

  /// Delay until the sub interval for starting the argument AB transition.
  ///
  /// Passing transition 0 sets the start time.
  /// Otherwise delays until the n'th sub_interval within the monitor refresh.
  void DelayUntil(unsigned int transition);

 private:
  /// Monitor refresh interval divided by the number of ab we will do
  const impl::Microseconds sub_interval_width_us_;
  /// When transition 0 called, the start time
  impl::Microseconds start_{impl::Microseconds(0)};
  /// Offset from transition O within monitor refresh interval
  impl::Microseconds base_offset_{impl::Microseconds(0)};
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_DELAY_H_
