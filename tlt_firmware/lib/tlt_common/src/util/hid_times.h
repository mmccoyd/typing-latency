/// Times of key press and release, plus host acknowledgment
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_HID_TIMES_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_HID_TIMES_H_

#include "pal/print.h"
#include "system/chrono.h"

namespace typing_latency_tester {

/// Times of press and release of key, plus host acknowledgment.
///
/// All times in microseconds.
struct HidTimes {
  /// Time of starting to queue the key press, from micros clock.
  impl::Microseconds press_us;
  /// Delta of press from first transition press modulo refresh interval
  impl::Microseconds press_delta_mod_refresh_us;

  /// Delay from queuing the key press till host acknowledgment.
  impl::Microseconds press_ack_delay_us;
  /// Delay from queuing the key press till release queuing.
  impl::Microseconds release_delay_us;
  /// Delay from queuing the key press till release host acknowledge.
  impl::Microseconds release_ack_delay_us;

  /// Print, suitable for JSON
  void PrintJson(TltPrint& out, bool trailing_comma = true) const;
};
}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_HID_TIMES_H_
