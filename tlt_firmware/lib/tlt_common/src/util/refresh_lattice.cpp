// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util/refresh_lattice.h"

#include <algorithm>
#include <cmath>

namespace typing_latency_tester {

void RefreshLattice::AdjustStart(double delta_us) {
  // Unsigned clock, so move by the magnitude in the sign's direction.
  const impl::Microseconds magnitude{
      static_cast<uint64_t>(std::round(std::fabs(delta_us)))};
  start_ = (delta_us < 0) ? start_ - magnitude : start_ + magnitude;
}

void RefreshLattice::NoteCrossing(impl::Microseconds cross_at) {
  // Fold into the running sum and range; the first crossing seeds the range.
  const double resid = ResidualOf(cross_at);
  if (count_ == 0) {
    low_us_ = resid;
    high_us_ = resid;
  } else {
    low_us_ = std::min(low_us_, resid);
    high_us_ = std::max(high_us_, resid);
  }
  sum_us_ += resid;
  ++count_;
}

std::optional<double> RefreshLattice::EndPass() {
  // Take this pass's set and clear for the next, whatever is decided below.
  const size_t count = count_;
  const double sum = sum_us_;
  const double spread = high_us_ - low_us_;
  count_ = 0;
  sum_us_ = 0.0;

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
  if (spread > kLatticeMaxSpreadUs) {
    return std::nullopt;
  }

  // Move part way toward where the set says the lattice sits.
  const double adjust = (sum / count) * kLatticeTrackGain;
  AdjustStart(adjust);
  return adjust;
}

double RefreshLattice::OffsetOfDouble(impl::Microseconds time) const {
  // fmod is exact, so a long elapsed span doesn't drift.
  return std::fmod(static_cast<double>((time - start_).count()), width_us_);
}
impl::Microseconds RefreshLattice::OffsetOf(impl::Microseconds time) const {
  // A time a hair before a lattice point rounds up to the width; that's 0.
  const auto rounded = static_cast<uint32_t>(std::round(OffsetOfDouble(time)));
  const auto width = static_cast<uint32_t>(std::round(width_us_));
  return impl::Microseconds((rounded >= width) ? 0 : rounded);
}
double RefreshLattice::ResidualOf(impl::Microseconds time) const {
  // Fold the upper half of the interval back as a negative offset.
  const double offset = OffsetOfDouble(time);
  return (offset > width_us_ / 2) ? offset - width_us_ : offset;
}

}  // namespace typing_latency_tester
