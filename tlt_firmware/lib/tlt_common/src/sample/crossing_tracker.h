// Determines when `B` goal is crossed among the subsamples; interpolates it.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_CROSSING_TRACKER_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_CROSSING_TRACKER_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "config.h"
#include "data_types.h"
#include "sample/interpolate.h"
#include "sample/ms_window.h"
#include "sample/util.h"

namespace typing_latency_tester {

/// Subsamples needed in a row at or past the goal to confirm a crossing.
constexpr size_t kBGoalHoldSubSamples = kBGoalHold.count() * kSubSamplesPerMs;

/// Determines when the `B` goal has been crossed, from collected subsamples.
///
/// The crossing run start is the first subsample at or past the goal
/// with the next `kBGoalHoldSubSamples - 1` also at or past.
/// Any subsample short resets the run.
///
/// Keeps only the count of the current run, where it began, and the
/// straddling pair: the last subsample short of the goal and the first at
/// or past it, captured when the run starts and dropped on a reset.
///
/// Times are μs from the reference, signed;
/// the first half of ms 0 precedes it.
///
/// The goal is defined in the subsamples' brightness unit, `CleanedBright`,
/// as `Baseline` makes it from their span,
/// so every comparison and the interpolation stay in that unit.
class CrossingTracker {
 public:
  /// Constructs from goal and direction to cross goal.
  constexpr CrossingTracker(CleanedBright goal, Direction direction)
      : goal_(goal), direction_(direction) {}

  /// Adds ms `n`'s subsamples, in order.
  ///
  /// `n` needs to count up by one per call from 0.
  ///
  /// Returns true once the crossing is confirmed; later calls change nothing.
  [[nodiscard]] bool AddMs(
      uint32_t n,
      const std::array<CleanedBright, kSubSamplesPerMs>& sub_samples);

  // Accessors

  /// Whether the crossing is confirmed.
  [[nodiscard]] constexpr bool found() const { return found_; }

  /// Returns the μs goal crossing interpolated between the straddling pair.
  ///
  /// Empty when it isn't confirmed, or the run began at the first subsample
  /// fed, so nothing precedes it.
  [[nodiscard]] std::optional<impl::OffsetUs> CrossUs() const;

 protected:
  /// Index of the window holding the confirmed run's first subsample.
  ///
  /// Not the `latency_ms`: that's the window holding the crossing.
  /// Only tests read it, through a subclass, to check which run the hold
  /// confirmed; the firmware sets it but doesn't read it.
  uint32_t run_start_idx_{0};

 private:
  /// Adds the next subsample of ms `n`.
  ///
  /// The subsamples need to be added in time order.
  void AddSubSample(uint32_t n, impl::OffsetUs time_us,
                    CleanedBright sub_sample);

  // Arguments

  const CleanedBright goal_;
  const Direction direction_;

  // Processing state

  /// Whether a prior brightness exists just before the current run.
  bool has_prior_{false};
  /// The prior brightness, if such exists.
  BrightnessAt<CleanedBright> prior_{};

  /// The run's first subsample.
  BrightnessAt<CleanedBright> run_start_{};

  /// Subsamples in the current run at or past the goal.
  size_t in_run_{0};

  /// Whether a last added brightness exists.
  bool has_last_{false};
  /// The last added subsample, to become `prior_` if a run starts next.
  BrightnessAt<CleanedBright> last_{};

  // Results

  bool found_{false};
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_CROSSING_TRACKER_H_
