// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util/refresh_delay.h"

#include <chrono>

namespace typing_latency_tester {

RefreshDelay::RefreshDelay(Board& board, const RefreshLattice& lattice,
                           size_t passes, size_t sub_intervals)
    : board_(board),
      lattice_(lattice),
      sub_interval_width_(lattice.Width() / sub_intervals),
      offset_width_(sub_interval_width_ / passes) {}

impl::Microseconds RefreshDelay::OffsetTarget(size_t pass, size_t sub) const {
  return std::chrono::round<impl::Microseconds>(OffsetTargetMicroF(pass, sub));
}
impl::MicrosecondsF RefreshDelay::OffsetTargetMicroF(size_t pass,
                                                     size_t sub) const {
  return sub * sub_interval_width_ + pass * offset_width_;
}

namespace {
const impl::Microseconds CALCULATE_BUDGET_US{500};
}

impl::Microseconds RefreshDelay::DelayUntil(size_t pass, size_t sub) const {
  // Pretend the current time is in the future to give us some compute time.
  const impl::Microseconds near_future = board_.micros() + CALCULATE_BUDGET_US;

  const auto near_offset{lattice_.OffsetOfMicroF(near_future)};
  const auto target_offset{OffsetTargetMicroF(pass, sub)};
  const auto delay_f = (target_offset >= near_offset)
                           ? (target_offset - near_offset)
                           : (target_offset + lattice_.Width()) - near_offset;
  const auto delay = std::chrono::round<impl::Microseconds>(delay_f);

  // Delay till the planned near future plus the delay til target offset
  // Clamp to 0 if near_future is in the past
  const auto now = board_.micros();
  const impl::Microseconds delay_til_near =
      (near_future > now) ? (near_future - now) : impl::Microseconds{0};
  board_.delayMicroseconds(delay_til_near + delay);

  // The time we come back will be a little after the target offset.
  return std::chrono::round<impl::Microseconds>(target_offset);
}

}  // namespace typing_latency_tester
