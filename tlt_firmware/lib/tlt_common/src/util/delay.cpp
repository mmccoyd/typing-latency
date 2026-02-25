// SPX-FileCopyrightText: 2026 Michael McCoyd
// SPX-License-Identifier: MIT

#include "util/delay.h"

#include <cmath>

namespace typing_latency_tester {

SyncDelay::SyncDelay(Board& board, float refresh_hz, uint samples)
    : board_(board),
      monitor_interval_us_(std::floor(1'000'000 / refresh_hz)),
      sub_interval_width_us_(
          std::floor(1'000'000 / (refresh_hz * (samples - 1)))) {}

void SyncDelay::DelayUntil(unsigned int cycle) {
  // Work based on elpased time since start of cycle 0, to handle 32-bit wrap.
  // If cycle 0, save current time as that reference. Return.
  if (cycle == 0) {
    start_time_ = board_.micros();
    return;
  }

  // For later cycles, compute target and wait for it
  // Target offset
  const uint32_t target_offset = cycle * sub_interval_width_us_;

  // Current offset
  const uint32_t now = board_.micros().count();
  const uint32_t elapsed_since_start = now - start_time_.count();
  const uint32_t now_offset = elapsed_since_start % monitor_interval_us_;

  // Delay to desired offset
  const uint32_t delay =
      (target_offset >= now_offset)
          ? (target_offset - now_offset)
          : (target_offset + monitor_interval_us_) - now_offset;
  board_.delayMicroseconds(impl::Microseconds(delay));
  // The time we come back will be a little after the target offset.
  return;
}

}  // namespace typing_latency_tester
