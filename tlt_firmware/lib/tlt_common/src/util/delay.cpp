// SPX-FileCopyrightText: 2026 Michael McCoyd
// SPX-License-Identifier: MIT

#include "util/delay.h"

namespace typing_latency_tester {

SyncDelay::SyncDelay(Board& board, float refresh_hz, size_t passes,
                     size_t sub_intervals)

    : board_(board),
      refresh_interval_(
          impl::Microseconds(static_cast<uint32_t>(1'000'000 / refresh_hz))),
      sub_interval_width_(impl::Microseconds(
          static_cast<uint32_t>(1'000'000 / (refresh_hz * sub_intervals)))),
      pass_offset_(impl::Microseconds(
          static_cast<uint32_t>(sub_interval_width_.count() / passes))) {}

void SyncDelay::SetStart() { start_time_ = board_.micros(); }

impl::Microseconds SyncDelay::OffsetOf(impl::Microseconds time) const {
  // works with 32-bit unsigned, as long as doen't overflow *and* pass start
  return (time - start_time_) % refresh_interval_;
}

impl::Microseconds SyncDelay::OffsetTarget(size_t pass, size_t sub) const {
  return impl::Microseconds(sub * sub_interval_width_.count() +
                            pass * pass_offset_.count());
}

impl::Microseconds SyncDelay::DelayUntil(size_t pass, size_t sub) const {
  // Work based on elapsed time since start of cycle 0, to handle 32-bit wrap.

  const auto current = OffsetOf(board_.micros());
  const auto target = OffsetTarget(pass, sub);
  const auto delay = (target >= current)
                         ? (target - current)
                         : (target + refresh_interval_) - current;
  board_.delayMicroseconds(delay);

  // The time we come back will be a little after the target offset.
  return target;
}

}  // namespace typing_latency_tester
