// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "refresh/delay.h"

#include <chrono>

namespace typing_latency_tester {

RefreshDelay::RefreshDelay(Board& board, const RefreshLattice& lattice,
                           size_t passes, size_t sub_intervals)
    : board_(board),
      lattice_(lattice),
      passes_(passes),
      sub_intervals_(sub_intervals) {}

impl::SpanUs RefreshDelay::OffsetTarget(size_t pass, size_t sub) const {
  return std::chrono::round<impl::SpanUs>(OffsetTargetMicroF(pass, sub));
}
impl::MicrosecondsF RefreshDelay::OffsetTargetMicroF(size_t pass,
                                                     size_t sub) const {
  // From the lattice's current period, which a fit can replace mid run
  const auto sub_interval_width = lattice_.period() / sub_intervals_;
  const auto offset_width = sub_interval_width / passes_;
  return sub * sub_interval_width + pass * offset_width;
}

namespace {
/// Time allowed for `DelayUntil` to compute its delay.
constexpr impl::SpanUs kCalculateBudget{500};
}  // namespace

impl::SpanUs RefreshDelay::DelayUntil(size_t pass, size_t sub) const {
  // Pretend the current time is in the future to give us some compute time.
  const impl::Microseconds near_future = board_.micros() + kCalculateBudget;

  const auto near_offset{lattice_.OffsetOfMicroF(near_future)};
  const auto target_offset{OffsetTargetMicroF(pass, sub)};
  const auto delay_f = (target_offset >= near_offset)
                           ? (target_offset - near_offset)
                           : (target_offset + lattice_.period()) - near_offset;
  const auto delay = std::chrono::round<impl::SpanUs>(delay_f);

  // Delay until the planned near future plus the delay until target offset.
  // Clamp to 0 if near_future is in the past; else the clock difference is
  // under the budget, so it narrows to a span.
  const auto now = board_.micros();
  const impl::SpanUs delay_til_near =
      (near_future > now)
          ? std::chrono::duration_cast<impl::SpanUs>(near_future - now)
          : impl::SpanUs{0};
  board_.delayMicroseconds(delay_til_near + delay);

  // The time we come back will be a little after the target offset.
  return std::chrono::round<impl::SpanUs>(target_offset);
}

}  // namespace typing_latency_tester
