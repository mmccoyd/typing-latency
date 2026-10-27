// The B goal line crossing among sub-samples: the first at or past the goal
// that stays there, placed between it and the one before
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

/// Sub-samples in a row at or past the goal needed to confirm a crossing:
/// the `kSamplesExtraSatisfy` ms wait from `config.h`, in sub-samples,
/// as the tracker counts sub-samples, not ms.
constexpr size_t kSubSamplesToSatisfy = kSamplesExtraSatisfy * kSubSamplesPerMs;

/// Feed each ms's sub-samples in order, to find
/// the `B` goal crossing:
/// the first sub-sample at or past the goal
/// with the next `kSubSamplesToSatisfy - 1` also there,
/// any one short resetting the wait.
///
/// Keeps only the count of the current run, where it began, and the
/// straddling pair: the last sub-sample short of the goal and the first at
/// or past it, captured when the run starts and dropped on a reset. Times
/// are µs from the reference, signed: the first half of ms 0 precedes it.
///
/// The goal arrives in the sub-samples' unit,
/// as `Baseline` makes it from their span,
/// so every comparison and the interpolation stay in that unit.
class CrossingTracker {
 public:
  // Create from goal and direction to cross it
  CrossingTracker(CleanedBright goal, Direction direction)
      : goal_(goal), direction_(direction) {}

  /// Feed ms `n`'s sub-samples, in order, `n` counting up by one per call
  /// from 0.
  /// Returns true once the crossing is confirmed; later calls change nothing.
  bool Feed(uint32_t n,
            const std::array<CleanedBright, kSubSamplesPerMs>& sub_samples);

  /// Whether the crossing is confirmed.
  [[nodiscard]] bool Found() const { return found_; }

  /// The ms whose window holds the confirmed run's first sub-sample.
  /// `latency_ms` is this, the full ms.
  [[nodiscard]] uint32_t RunStartMs() const { return run_start_ms_; }

  /// Center time of the confirmed run's first sub-sample.
  [[nodiscard]] int64_t RunStartUs() const { return run_start_.time_us; }

  /// The goal crossing interpolated between the straddling pair; none
  /// when it isn't confirmed, or the run began at the first sub-sample
  /// fed, so nothing precedes it.
  [[nodiscard]] tl::expected<int64_t, bool> CrossUs() const;

 private:
  /// Process the next sub-sample of ms `n`; the sub-samples need to be
  /// fed to it in time order
  void Step(uint32_t n, int64_t time_us, CleanedBright sub_sample);

  CleanedBright goal_;
  Direction direction_;

  /// Whether the crossing was found
  bool found_{false};

  /// Sub-samples in the current run at or past the goal
  size_t in_run_{0};

  /// Whether a prior brightness exists just before the current run
  bool has_prior_{false};
  /// The prior brightness, if such exists
  BrightnessAt<CleanedBright> prior_{};

  /// The run's first sub-sample
  BrightnessAt<CleanedBright> run_start_{};
  /// The index of the ms with the run's first sub-sample
  uint32_t run_start_ms_{0};

  /// Whether a last fed brightness exists
  bool has_last_{false};
  /// The last fed sub-sample, to become `prior_` if a run starts next
  BrightnessAt<CleanedBright> last_{};
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_CROSSING_H_
