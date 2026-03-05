// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util/refresh_delay.h"

namespace typing_latency_tester {

RefreshDelay::RefreshDelay(Board& board, float refresh_hz, size_t passes,
                           size_t sub_intervals)

    : board_(board),
      refresh_hz_(refresh_hz),
      refresh_width_us_(1'000'000.0 / refresh_hz),
      sub_interval_width_us_(refresh_width_us_ / sub_intervals),
      offset_width_us_(sub_interval_width_us_ / passes) {}

void RefreshDelay::SetStart() { start_time_ = board_.micros(); }

impl::Microseconds RefreshDelay::OffsetOf(impl::Microseconds time) const {
  return impl::Microseconds(
      static_cast<uint32_t>(std::round(OffsetOfDouble(time))));
}
double RefreshDelay::OffsetOfDouble(impl::Microseconds time) const {
  // Going through double math to avoid drift from an integer elapsed_width.
  const impl::Microseconds elapsed = time - start_time_;
  const double elapsed_seconds = elapsed.count() / 1'000'000.0;
  const double elapsed_intervals = elapsed_seconds * refresh_hz_;
  const double elapsed_partial =
      elapsed_intervals - static_cast<uint32_t>(elapsed_intervals);
  return elapsed_partial * refresh_width_us_;
}

impl::Microseconds RefreshDelay::OffsetTarget(size_t pass, size_t sub) const {
  return impl::Microseconds(
      static_cast<uint32_t>(std::round(OffsetTargetDouble(pass, sub))));
}
double RefreshDelay::OffsetTargetDouble(size_t pass, size_t sub) const {
  return sub * sub_interval_width_us_ + pass * offset_width_us_;
}

impl::Microseconds RefreshDelay::DelayUntil(size_t pass, size_t sub) const {
  // Work based on elapsed time since start of cycle 0, to handle 32-bit wrap.

  const double current{OffsetOfDouble(board_.micros())};
  const double target{OffsetTargetDouble(pass, sub)};
  const auto delay_us = (target >= current)
                            ? (target - current)
                            : (target + refresh_width_us_) - current;
  const impl::Microseconds delay(static_cast<uint32_t>(std::round(delay_us)));
  board_.delayMicroseconds(delay);

  // The time we come back will be a little after the target offset.
  return impl::Microseconds(static_cast<uint32_t>(std::round(target)));
}

}  // namespace typing_latency_tester
