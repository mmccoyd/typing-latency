// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util/refresh_delay.h"

#include <cmath>

namespace typing_latency_tester {

RefreshDelay::RefreshDelay(Board& board, double refresh_interval_us,
                           size_t passes, size_t sub_intervals)
    : board_(board),
      refresh_width_us_(refresh_interval_us),
      sub_interval_width_us_(refresh_width_us_ / sub_intervals),
      offset_width_us_(sub_interval_width_us_ / passes) {}

impl::Microseconds RefreshDelay::OffsetOf(impl::Microseconds time) const {
  return impl::Microseconds(
      static_cast<uint32_t>(std::round(OffsetOfDouble(time))));
}
double RefreshDelay::OffsetOfDouble(impl::Microseconds time) const {
  // Going through double math to avoid drift from an integer elapsed_width.
  const impl::Microseconds elapsed = time - start_time_;
  const double elapsed_intervals = elapsed.count() / refresh_width_us_;
  const double elapsed_partial =
      elapsed_intervals - static_cast<uint32_t>(elapsed_intervals);
  return elapsed_partial * refresh_width_us_;
}

double RefreshDelay::ResidualOf(impl::Microseconds time) const {
  // Fold the upper half of the interval back as a negative offset.
  const double offset = OffsetOfDouble(time);
  return (offset > refresh_width_us_ / 2) ? offset - refresh_width_us_ : offset;
}

void RefreshDelay::AdjustStart(double delta_us) {
  // Unsigned clock, so move by the magnitude in the sign's direction.
  const impl::Microseconds magnitude{
      static_cast<uint64_t>(std::round(std::fabs(delta_us)))};
  start_time_ =
      (delta_us < 0) ? start_time_ - magnitude : start_time_ + magnitude;
}

impl::Microseconds RefreshDelay::OffsetTarget(size_t pass, size_t sub) const {
  return impl::Microseconds(
      static_cast<uint32_t>(std::round(OffsetTargetDouble(pass, sub))));
}
double RefreshDelay::OffsetTargetDouble(size_t pass, size_t sub) const {
  return sub * sub_interval_width_us_ + pass * offset_width_us_;
}

namespace {
const impl::Microseconds CALCULATE_BUDGET_US{500};
}

impl::Microseconds RefreshDelay::DelayUntil(size_t pass, size_t sub) const {
  // Pretend the current time is in the future to give us some compute time.
  const impl::Microseconds near_future = board_.micros() + CALCULATE_BUDGET_US;

  const double near_offset_us{OffsetOfDouble(near_future)};
  const double target_offset_us{OffsetTargetDouble(pass, sub)};
  const double delay_us =
      (target_offset_us >= near_offset_us)
          ? (target_offset_us - near_offset_us)
          : (target_offset_us + refresh_width_us_) - near_offset_us;
  const impl::Microseconds delay{static_cast<uint32_t>(std::round(delay_us))};

  // Delay till the planned near future plus the delay til target offset
  // Clamp to 0 if near_future is in the past
  const auto now = board_.micros();
  const impl::Microseconds delay_til_near =
      (near_future > now) ? (near_future - now) : impl::Microseconds{0};
  board_.delayMicroseconds(delay_til_near + delay);

  // The time we come back will be a little after the target offset.
  return impl::Microseconds(
      static_cast<uint32_t>(std::round(target_offset_us)));
}

}  // namespace typing_latency_tester
