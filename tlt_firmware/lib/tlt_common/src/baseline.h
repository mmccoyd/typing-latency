// Measured A and B baseline ranges, separation, and goal if sufficient.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BASELINE_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BASELINE_H_

#include <cstdint>
#include <optional>
#include <string_view>

#include "pal/board.h"
#include "pal/print.h"
#include "pattern/pattern.h"
#include "sample/sample_array.h"
#include "sample/util.h"

namespace typing_latency_tester {

/// Why a baseline doesn't give a clear goal to time against.
///
/// The wire's `goal_fail_reason`.
enum class GoalFail : uint8_t {
  /// A baseline came back short.
  ///
  /// `Baseline::bright_fail()` says how.
  /// The goal is still placed if both ranges formed and are apart.
  kSamplingFailed,
  /// The ranges are too close.
  ///
  /// Apart by too little still creates a goal,
  /// overlapping in whole codes leaves no goal.
  kLowSeparation,
};

/// Returns the wire's `goal_fail_reason` value.
[[nodiscard]] std::string_view WireName(GoalFail fail);

/// A test's baseline A and B ranges and `B` goal, from a Pattern.
///
/// The ranges, their separation, and the goal are in the subsamples' unit,
/// `CleanedBright`.
/// The ranges span the subsamples seen,
/// to match how the `B` crossing hold-wait is judged.
/// The goal compares directly with both subsamples and ms means,
/// as both are in that unit.
/// The wire and the user get whole codes,
/// so range overlap is judged in whole codes.
///
/// The main entry point is `Baseline(board, pattern)`,
/// then `RestoreToStart` once the caller has reported the measurement.
///
/// When built that way, the Baseline can be in a few key states.
///
/// Each of the A and B ranges is formed from its own sampling.
///
/// | Sampling              | Samples   | Range       | Error       |
/// |-----------------------|-----------|-------------|-------------|
/// | full                  | all 20    | formed      |             |
/// | stream error partway  | 1 to 19   | formed      | sample fail |
/// | stream error at ms 0  | none      | empty       | sample fail |
///
/// Defining the B goal depends on having two formed ranges,
/// each of which might have sample fails.
///
/// | Ranges    |  Goal   | Separation | Goal Fail | Test Advice |
/// |-----------|---------|------------|-----------|-------------|
/// | good      |  placed | good       | none      | continue    |
/// |      fail |  placed | good       | sampling  | stop        |
/// | good/fail |  placed | low        | low sep   | stop        |
/// | good/fail |  none   | overlap    | low sep   | stop        |
/// | missing   |  none   | n/a        | sampling  | stop        |
class Baseline {
 public:
  /// Constructs with no samples, no ranges, and so no goal.
  explicit Baseline() = default;

  /// Constructs by measuring A and B brightness, leaving the screen showing B.
  ///
  /// The screen is left as sampled so the caller can use the
  /// `Baseline::RestoreToStart` settle to drain the Run's CDC send as well.
  explicit Baseline(Board& board, const Pattern& pattern);

  /// Constructs from values.
  ///
  /// The ranges are empty for a baseline with no brightness,
  /// and `bright_fail` is the stream error that cut a baseline short, if any.
  explicit Baseline(std::optional<MinMax> min_max_a,
                    std::optional<MinMax> min_max_b,
                    std::optional<ReadsError> bright_fail = std::nullopt)
      : min_max_a_(min_max_a),
        min_max_b_(min_max_b),
        bright_fail_(bright_fail) {
    ComputeRelations();
  }

  /// Returns the brightness goal that completes the A->B transition.
  ///
  /// In the subsamples' unit.
  /// The single source of truth for the threshold: the sampler watches
  /// for it and the host receives it in the start message, rounded to
  /// whole codes.
  /// The host might do other things,
  /// but this is what the device measured latency against.
  ///
  /// Empty when there's no gap to place it in: a range is missing, or the
  /// ranges overlap in whole codes.
  /// Two ranges that are apart place it,
  /// even when `goal_fail()` advises stopping the test.
  [[nodiscard]] std::optional<CleanedBright> BGoal() const;

  /// Resets the screen from B to A and the cursor to the sensor.
  ///
  /// Lets it settle after, undoing what measuring left behind.
  void RestoreToStart(Board& board, const Pattern& pattern) const;

  /// Prints baseline A's range to USB serial, null if missing.
  void SerialPrintA(TltPrint& cdc, bool trailing_comma = true) const;
  /// Prints baseline B's range to USB serial, null if missing.
  void SerialPrintB(TltPrint& cdc, bool trailing_comma = true) const;
  /// Types to the user why the run shouldn't time against this baseline.
  ///
  /// The reason in words, then the two ranges, `[---]` for a missing one.
  /// Types nothing without a `goal_fail()`.
  void TypeGoalFailReport(Board& board) const;

  /// Returns the ms samples A's measurement took.
  ///
  /// The start message reports their mean.
  [[nodiscard]] const SampleArraySmall& base_a() const { return base_a_; }
  /// Returns the ms samples B's measurement took.
  [[nodiscard]] const SampleArraySmall& base_b() const { return base_b_; }
  /// Returns the stream error that cut a baseline short, A's first, if any.
  [[nodiscard]] std::optional<ReadsError> bright_fail() const {
    return bright_fail_;
  }
  /// Returns whether the ranges overlap in whole codes.
  ///
  /// Meaningful only with both ranges, as are the direction and separation.
  [[nodiscard]] bool overlap() const { return overlap_; }
  /// Returns the direction of change from A to B.
  [[nodiscard]] Direction direction() const { return direction_; }
  /// Returns the size of the gap between A and B.
  [[nodiscard]] CleanedBright separation() const { return separation_; }
  /// Returns why the run shouldn't time against this baseline, if so.
  [[nodiscard]] std::optional<GoalFail> goal_fail() const { return goal_fail_; }

 private:
  /// Derives overlap, separation, direction, and any goal failure.
  ///
  /// From the A and B ranges and the brightness failure.
  /// Both constructors call this so every Baseline is fully consistent.
  void ComputeRelations();

  // Data

  /// The ms samples each state's measurement took.
  SampleArraySmall base_a_;
  SampleArraySmall base_b_;
  /// Span of A's subsamples; empty if A has no brightness.
  std::optional<MinMax> min_max_a_;
  /// Span of B's subsamples; empty if B has no brightness.
  std::optional<MinMax> min_max_b_;
  /// The stream error that cut a baseline short, A's first, if any.
  std::optional<ReadsError> bright_fail_;

  // Data relation, meaningful only with both ranges

  /// Whether the ranges overlap in whole codes.
  bool overlap_{true};
  /// Direction of change from A to B.
  Direction direction_{Direction::kIncrease};
  /// Size of the gap between A and B.
  CleanedBright separation_{0};

  /// Why the run shouldn't time against this baseline, if it shouldn't.
  std::optional<GoalFail> goal_fail_;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BASELINE_H_
