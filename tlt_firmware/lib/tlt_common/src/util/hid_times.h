// Times of key press and release, plus host acknowledgment.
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
/// `press_us` is an absolute clock reading;
/// the other times are deltas from it, as 32-bit spans,
/// except `press_delta_mod_refresh_us`,
/// which is `press_us`'s offset within the monitor refresh interval.
///
/// `Board::Type(Key)` sets all of them except `press_delta_mod_refresh_us`,
/// which is set by `Sampler::ABSampler::Sample()`.
///
/// Example, one timed transition, as sent in the `ab` message
/// (`docs/source/_static/demo_refresh_rate/observed_rate.json`, id 1;
/// plus an illustrative frame number):
///
///     field                        value      JSON key
///     press_us                     159302344  hid_press_que_us
///     press_ack_delay_us                 135  hid_press_ack_from_press_us
///     release_delay_us                   139  hid_release_que_from_press_us
///     release_ack_delay_us              1135  hid_release_ack_from_press_us
///
///     press_ack_frame                    527  hid_press_ack_frame
///
///     press_delta_mod_refresh_us        3343  hid_press_que_from_refresh_us
///
/// The press was queued 3.3 ms into the 10 ms refresh interval,
/// the host polled it 135 μs later, the release was queued right after
/// the press ack, and the host polled the release one USB frame later.
struct HidTimes {
  /// Time of starting to queue the key press, from micros clock.
  impl::Microseconds press_us{};
  /// Delay from queuing the key press till host acknowledgment.
  impl::SpanUs press_ack_delay_us{};
  /// Delay from queuing the key press till release queuing.
  impl::SpanUs release_delay_us{};
  /// Delay from queuing the key press till the host acknowledges the release.
  impl::SpanUs release_ack_delay_us{};

  /// USB frame number of the press's host acknowledgment, 0 to 2,047.
  ///
  /// From the start-of-frame (SOF) packet that opened the ack's 1 ms frame.
  /// Wraps every 2.048 s. The host side of the bus sees the same number,
  /// so it links this press to a host-side log of the same report.
  uint16_t press_ack_frame{};

  /// Delta of press from first transition press modulo refresh interval.
  impl::SpanUs press_delta_mod_refresh_us{};

  /// Prints, suitable for JSON.
  void PrintJson(TltPrint& out, bool trailing_comma = true) const;
};
}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_HID_TIMES_H_
