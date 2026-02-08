// SPX-FileCopyrightText: 2026 Michael McCoyd
// SPX-License-Identifier: MIT

#include "util/delay.h"

// #include <ArduinoLog.h>

#include "config.h"

namespace typing_latency_tester {

namespace {
/// Monitor refresh interval in microseconds, based on assumed refresh rate
constexpr auto monitor_interval_us_{1000000 / kMonitorRefreshHz};
}  // namespace

SyncDelay::SyncDelay(Board& board, uint sub_intervals)
    : board_(board),
      sub_interval_width_us_(
          impl::Microseconds(1000000 / kMonitorRefreshHz / sub_intervals)) {}

void SyncDelay::DelayUntil(unsigned int cycle) {
  // if cycle 0, save time as the real start time, and return
  if (cycle == 0) {
    start_ = board_.micros();
    base_offset_ = impl::Microseconds(start_.count() % monitor_interval_us_);
    // Log.traceln("SyncDelay: monitor interval us: %u", monitor_interval_us_);
    // Log.traceln("SyncDelay: start time %u, offset %u, sub int: %u",
    // start_.count(), base_offset_.count(),
    // sub_interval_width_us_.count());
    return;
  }

  // If later cycle, compute target and wait for it
  // Target time
  const auto target_offset =
      (base_offset_.count() + cycle * sub_interval_width_us_.count()) %
      monitor_interval_us_;
  // Current time offset
  const auto now_offset = board_.micros().count() % monitor_interval_us_;

  // Delay to desired offset (which will wrap if needed)
  // const auto delay = (target_offset + monitor_interval_us_ - now_offset) %
  //                    monitor_interval_us_;
  const auto delay = (target_offset >= now_offset)
                         ? (target_offset - now_offset)
                         : (target_offset + monitor_interval_us_ - now_offset);

  // Serial1.printf(
  // "SyncDelay: cycle %3u, offset now %6u, target %6u, delay %6u\r\n", cycle,
  // now_offset, target_offset, delay);
  board_.delayMicroseconds(impl::Microseconds(delay));
  return;
}

}  // namespace typing_latency_tester