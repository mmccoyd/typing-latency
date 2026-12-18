// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sample/crossing_tracker.h"

namespace typing_latency_tester {

bool CrossingTracker::AddMs(
    uint32_t n,
    const std::array<CleanedBright, kSubSamplesPerMs>& sub_samples) {
  // Add each subsample in order, until found
  for (size_t k = 0; k < kSubSamplesPerMs && !found_; ++k) {
    AddSubSample(n, SubSampleCenterUs(n, k), sub_samples[k]);
  }
  return found_;
}

void CrossingTracker::AddSubSample(uint32_t n, impl::OffsetUs time_us,
                                   CleanedBright sub_sample) {
  // Any short of the goal resets the wait; at or past it extends the run
  const bool is_short = direction_ == Direction::kIncrease ? sub_sample < goal_
                                                           : goal_ < sub_sample;
  if (is_short) {
    in_run_ = 0;
  } else {
    // A run starting here straddles the goal with the subsample before
    if (in_run_ == 0) {
      run_start_ = {.time_us = time_us, .bright = sub_sample};
      run_start_idx_ = n;
      prior_ = last_;
      has_prior_ = has_last_;
    }
    ++in_run_;
    if (in_run_ == kBGoalHoldSubSamples) {
      found_ = true;
    }
  }
  last_ = {.time_us = time_us, .bright = sub_sample};
  has_last_ = true;
}

std::optional<impl::OffsetUs> CrossingTracker::CrossUs() const {
  if (!found_ || !has_prior_) {
    return std::nullopt;
  }
  return InterpolateCross(prior_, run_start_, goal_);
}

}  // namespace typing_latency_tester
