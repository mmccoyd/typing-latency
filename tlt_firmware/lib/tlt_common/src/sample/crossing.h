// The B goal line crossing found and interpolated among the sub-samples.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_CROSSING_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_CROSSING_H_

#include <tl/expected.h>

#include <array>
#include <cstddef>
#include <cstdint>

#include "config.h"
#include "data_types.h"
#include "sample/interpolate.h"
#include "sample/ms_window.h"
#include "sample/util.h"

namespace typing_latency_tester {

/// Sub-samples needed in a row at or past the goal to confirm a crossing.
constexpr size_t kBGoalHoldSubSamples = kBGoalHold.count() * kSubSamplesPerMs;

/// Adds each ms's sub-samples in order, to find the `B` goal crossing.
///
/// The crossing run start is the first sub-sample at or past the goal
/// with the next `kBGoalHoldSubSamples - 1` also at or past,
/// any sub-sample short resets the wait.
///
/// Keeps only the count of the current run, where it began, and the
/// straddling pair: the last sub-sample short of the goal and the first at
/// or past it, captured when the run starts and dropped on a reset.
///
/// Times are µs from the reference, signed;
/// the first half of ms 0 precedes it.
///
/// The goal is defined in the sub-samples' brightness unit, CleanedBright,
/// as `Baseline` makes it from their span,
/// so every comparison and the interpolation stay in that unit.
class CrossingTracker {
 public:
  // Construct from goal and direction to cross goal
  CrossingTracker(CleanedBright goal, Direction direction)
      : goal_(goal), direction_(direction) {}

  /// Add ms `n`'s sub-samples, in order.
  ///
  /// `n` needs to count up by one per call from 0.
  ///
  /// Returns true once the crossing is confirmed; later calls change nothing.
  bool AddMs(uint32_t n,
             const std::array<CleanedBright, kSubSamplesPerMs>& sub_samples);

  // Accessors

  /// Whether the crossing is confirmed.
  [[nodiscard]] bool Found() const { return found_; }

  /// The µs goal crossing interpolated between the straddling pair.
  ///
  /// None when it isn't confirmed, or the run began at the first sub-sample
  /// fed, so nothing precedes it.
  [[nodiscard]] tl::expected<impl::OffsetUs, bool> CrossUs() const;

  /// The µs of the confirmed run's first sub-sample, its center.
  ///
  /// Stands in for the crossing when nothing precedes the run to place
  /// the crossing.
  [[nodiscard]] impl::OffsetUs RunStartUs() const { return run_start_.time_us; }

  /// Index of the window holding the confirmed run's first sub-sample.
  ///
  /// Not the `latency_ms`: that's the window holding the crossing.
  /// Used by tests.
  [[nodiscard]] uint32_t RunStartIdx() const { return run_start_idx_; }

 private:
  /// Add the next sub-sample of ms `n`.
  ///
  /// The sub-samples need to be added in time order
  void AddSubSample(uint32_t n, impl::OffsetUs time_us,
                    CleanedBright sub_sample);

  // Arguments

  const CleanedBright goal_;
  const Direction direction_;

  // Processing state

  /// Whether a prior brightness exists just before the current run
  bool has_prior_{false};
  /// The prior brightness, if such exists
  BrightnessAt<CleanedBright> prior_{};

  /// The run's first sub-sample
  BrightnessAt<CleanedBright> run_start_{};

  /// Sub-samples in the current run at or past the goal
  size_t in_run_{0};

  /// Whether a last added brightness exists
  bool has_last_{false};
  /// The last added sub-sample, to become `prior_` if a run starts next
  BrightnessAt<CleanedBright> last_{};

  // Results

  bool found_{false};

  /// Index of the window with the run's first sub-sample
  uint32_t run_start_idx_{0};
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_CROSSING_H_
