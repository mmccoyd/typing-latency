// Measured A and B baseline brightness ranges from a Pattern, possibly logged
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BASELINE_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BASELINE_H_

#include "pal/board.h"
#include "pal/print.h"
#include "pattern/pattern.h"
#include "sample/sample_array.h"
#include "sample/util.h"

namespace typing_latency_tester {

/// A test's baseline A and B brightness MinMax ranges from a Pattern.
///
/// The ranges, their separation, and the goal are in the sub-samples' unit,
/// `CleanedBright`: the ranges span the sub-samples each state's sampling
/// saw, so a trough the crossing wait would see widens the range it sits
/// in, and the goal compares with sub-samples and ms means directly.
/// The wire and the user get whole codes.
///
/// Main entry point is Baseline(board, pattern), then RestoreToStart once
/// the caller has reported the measurement.
struct Baseline {
 public:
  /// Zeros and flagged not valid
  explicit Baseline() = default;

  /// Measure A and B baseline brightness, leaving the screen showing B.
  ///
  /// The screen is left as sampled so the caller can use the
  /// `Baseline::RestoreToStart` settle to drain the Run's CDC send as well.
  explicit Baseline(Board& board, const Pattern& pattern);

  /// From values
  explicit Baseline(MinMax min_max_a, MinMax min_max_b)
      : valid(true), min_max_a(min_max_a), min_max_b(min_max_b) {
    ComputeRelations();
  }

  /// Brightness goal the sampler treats as completing the A->B transition,
  /// in the sub-samples' unit.
  ///
  /// The single source of truth for the threshold: the sampler watches
  /// for it and the host receives it in the start message, rounded to
  /// whole codes.
  /// The host might do other things,
  /// but this is what the device measured latency against.
  [[nodiscard]] CleanedBright BGoal() const;

  /// Return the screen from B to A and the cursor to the sensor, and let
  /// it settle, undoing what measuring left behind.
  void RestoreToStart(Board& board, const Pattern& pattern) const;

  /// Print baseline A to USB serial
  void SerialPrintA(TltPrint& cdc, bool trailing_comma = true) const;
  /// Print baseline B to USB serial
  void SerialPrintB(TltPrint& cdc, bool trailing_comma = true) const;
  /// Print to keyboard
  void TypeShort(Board& board) const;

  // Data

  bool valid = false;
  /// The ms samples each state's measurement took; the start message
  /// reports their means.
  SampleArraySmall base_a_;
  SampleArraySmall base_b_;
  MinMax min_max_a;  /// Span of A's sub-samples
  MinMax min_max_b;  /// Span of B's sub-samples

  // Data relation

  bool overlap_{true};  /// Ranges overlap
  Direction direction_{
      Direction::kIncrease};     /// Direction of change from A to B
  CleanedBright separation_{0};  /// Size of the gap between A and B

 private:
  /// Derive overlap, separation, and direction from the A and B ranges.
  /// Both constructors call this so every Baseline is fully consistent.
  void ComputeRelations();
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BASELINE_H_
