// The B goal line crossing among sub-samples: the first at or past the goal
// that stays there, placed between it and the one before
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_CROSSING_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_CROSSING_H_

#include <tl/expected.h>

#include <array>
#include <cstddef>
#include <cstdint>

#include "../data_types.h"
#include "config.h"
#include "interpolate.h"
#include "ms_window.h"
#include "util.h"

namespace typing_latency_tester {

/// Sub-samples in a row at or past the goal needed to confirm a crossing:
/// the `kSamplesExtraSatisfy` ms of 1 ms samples the burst sampler waits, as
/// sub-samples.
constexpr size_t kSubSamplesToSatisfy = kSamplesExtraSatisfy * kSubSamplesPerMs;

/// Iterator body
/// Feed each ms's sub-samples in order, to find
/// the `B` goal crossing:
/// the first sub-sample at or past the goal
/// with the next `kSubSamplesToSatisfy - 1` also there,
/// any one short resetting the wait.
/// As `SampleArray` does on 1 ms samples.
///
/// Keeps only the count of the current run, where it began, and the
/// straddling pair: the last sub-sample short of the goal and the first at
/// or past it, captured when the run starts and dropped on a reset. Times
/// are µs from the reference, signed: the first half of ms 0 precedes it.
///
/// The goal arrives in codes and is scaled to the sub-samples' unit once,
/// here, so every comparison and the interpolation stay in that unit.
class CrossingTracker {
 public:
  // Create from goal and direction to cross it
  CrossingTracker(Brightness goal, Direction direction)
      : goal_(SubSampleFromCodes(goal)), direction_(direction) {}

  /// Feed ms `n`'s sub-samples, in order, `n` counting up by one per call
  /// from 0.
  /// Returns true once the crossing is confirmed; later calls change nothing.
  bool Feed(uint32_t n,
            const std::array<CleanedBright, kSubSamplesPerMs>& sub_samples);

  /// Whether the crossing is confirmed.
  [[nodiscard]] bool Found() const { return found_; }

  /// Center time of the confirmed run's first sub-sample.
  /// `latency_ms` comes from this.
  [[nodiscard]] int64_t RunStartUs() const { return run_start_.time_us; }

  /// The goal crossing interpolated between the straddling pair; none
  /// when it isn't confirmed, or the run began at the first sub-sample
  /// fed, so nothing precedes it.
  [[nodiscard]] tl::expected<int64_t, bool> CrossUs() const;

 private:
  /// One sub-sample, in order
  void Step(int64_t time_us, CleanedBright sub_sample);

  CleanedBright goal_;
  Direction direction_;

  bool found_{false};
  /// Sub-samples in the current run at or past the goal
  size_t in_run_{0};
  /// The run's first sub-sample, and the one short of the goal before it
  BrightnessAt<CleanedBright> run_start_{};
  BrightnessAt<CleanedBright> prior_{};
  bool has_prior_{false};
  /// The sub-sample fed last, to become `prior_` if a run starts next
  BrightnessAt<CleanedBright> last_{};
  bool has_last_{false};
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_CROSSING_H_
