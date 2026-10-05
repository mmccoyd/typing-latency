/// Times of key press and release, plus host acknowledgment
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_HID_TIMES_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_HID_TIMES_H_

#include "data_types.h"
#include "pal/print.h"

namespace typing_latency_tester {

/// Times of press and release of key, plus host acknowledgment.
///
/// All times in microseconds.
struct HidTimes {
  /// Time of starting to queue the key press, from micros clock.
  ///
  /// Use: Board::Type(Key) should set.
  impl::Microseconds press_us{};

  /// Delta of press from first transition press modulo refresh interval
  ///
  /// Use: Sampler::Run() should set.
  impl::Microseconds press_delta_mod_refresh_us{};

  /// Delay from queuing the key press till host acknowledgment.
  ///
  /// Use: Board::Type(Key) should set.
  impl::Microseconds press_ack_delay_us{};
  /// USB frame number of the press's host acknowledgment, 0 to 2,047.
  ///
  /// From the start-of-frame (SOF) packet that opened the ack's 1 ms frame.
  /// Wraps every 2.048 s. The host side of the bus sees the same number,
  /// so it links this press to a host-side log of the same report.
  ///
  /// Use: Board::Type(Key) should set.
  uint16_t press_ack_frame{};
  /// Delay from queuing the key press till release queuing.
  ///
  /// Use: Board::Type(Key) should set.
  impl::Microseconds release_delay_us{};
  /// Delay from queuing the key press till release host acknowledge.
  ///
  /// Use: Board::Type(Key) should set.
  impl::Microseconds release_ack_delay_us{};

  /// Print, suitable for JSON
  void PrintJson(TltPrint& out, bool trailing_comma = true) const;
};
}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_HID_TIMES_H_
