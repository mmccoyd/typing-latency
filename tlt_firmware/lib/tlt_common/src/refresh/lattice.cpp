// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "refresh/lattice.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace typing_latency_tester {

void RefreshLattice::AdjustStart(impl::MicrosecondsF delta) {
  // Unsigned clock, so move by the magnitude in the sign's direction.
  const auto magnitude =
      std::chrono::round<impl::Microseconds>(std::chrono::abs(delta));
  start_ = (delta.count() < 0) ? start_ - magnitude : start_ + magnitude;
}

bool RefreshLattice::Adopt(impl::MicrosecondsF period,
                           impl::Microseconds start) {
  // Tracking off: the lattice stays as selected, whatever the crossings say.
  if (!track_) {
    return false;
  }
  period_ = period;
  start_ = start;
  return true;
}

void RefreshLattice::NoteCrossing(impl::Microseconds cross_at) {
  // Fold into the running sum and range; the first crossing seeds the range.
  const auto resid = ResidualOf(cross_at);
  if (count_ == 0) {
    low_ = resid;
    high_ = resid;
  } else {
    low_ = std::min(low_, resid);
    high_ = std::max(high_, resid);
  }
  sum_ += resid;
  ++count_;
}

std::optional<impl::MicrosecondsF> RefreshLattice::EndPass() {
  // Take this pass's set and clear for the next, whatever is decided below.
  const size_t count = count_;
  const auto sum = sum_;
  const auto spread = high_ - low_;
  count_ = 0;
  sum_ = impl::MicrosecondsF{};

  // Tracking off: the set is observed but never applied.
  if (!track_) {
    return std::nullopt;
  }

  // One crossing has no spread to judge by, so it can't vouch for itself.
  if (count < 2) {
    return std::nullopt;
  }

  // Only a tight set is on the lattice; a wide one is a wrong Hz or a set
  // straddling the half-frame mark.
  if (spread > kLatticeMaxSpread) {
    return std::nullopt;
  }

  // Move by the gain toward where the set says the lattice sits.
  const auto adjust = (sum / count) * kLatticeTrackGain;
  AdjustStart(adjust);
  return adjust;
}

impl::MicrosecondsF RefreshLattice::OffsetOfMicroF(
    impl::Microseconds time) const {
  // fmod is exact, so a long elapsed span doesn't drift. The declaration
  // widens the whole-microsecond difference to the fractional type.
  const impl::MicrosecondsF elapsed = time - start_;
  return impl::MicrosecondsF{std::fmod(elapsed.count(), period_.count())};
}
impl::Microseconds RefreshLattice::OffsetOf(impl::Microseconds time) const {
  // A time a hair before a lattice point rounds up to the period; that's 0.
  const auto rounded =
      std::chrono::round<impl::Microseconds>(OffsetOfMicroF(time));
  const auto period = std::chrono::round<impl::Microseconds>(period_);
  return (rounded >= period) ? impl::Microseconds{0} : rounded;
}
impl::MicrosecondsF RefreshLattice::ResidualOf(impl::Microseconds time) const {
  // Fold the upper half of the interval back as a negative offset.
  const auto offset = OffsetOfMicroF(time);
  return (offset > period_ / 2) ? offset - period_ : offset;
}

}  // namespace typing_latency_tester
