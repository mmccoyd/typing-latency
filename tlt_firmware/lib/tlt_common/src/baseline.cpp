// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "baseline.h"

#include <ArduinoLog.h>

#include <string_view>

#include "pal/board.h"
#include "sample/ms_window.h"
#include "sample/util.h"

namespace typing_latency_tester {
namespace {
/// Delay after typing and before measuring to find normal brightness range.
constexpr auto kDelayToSee{400_ms};
/// Samples to take for each of A and B baselines.
constexpr auto kSamplesToTake{kSamplesSmall};

/// Minimum brightness separation advised for the test to continue.
///
/// Between the A and B spans the subsamples saw, in codes.
/// The low ~3 bits of the `RawBright` are noise, about 8 codes,
/// so this is 1.5 times the raw-read noise (1.5 * 8 = 12).
constexpr CleanedBright kSeparationNeeded = SubSampleFromCodes(RawBright{12});

/// Prints a range for the start message, or null if the baseline has none.
void SerialPrintRange(TltPrint& cdc, std::string_view key,
                      const std::optional<MinMax>& range, bool trailing_comma) {
  cdc.print("    \"");
  cdc.print(key);
  cdc.print("\": ");
  if (range) {
    range->SerialPrint(cdc);
  } else {
    cdc.print("null");
  }
  if (trailing_comma) {
    cdc.println(",");
  } else {
    cdc.println();
  }
}

/// Types a range, or `[---]` if the baseline has none.
void TypeRange(Board& board, const std::optional<MinMax>& range) {
  if (range) {
    range->TypeShort(board);
  } else {
    board.Type("[---]");
  }
}
}  // namespace

std::string_view WireName(GoalFail fail) {
  switch (fail) {
    using enum GoalFail;
    case kSamplingFailed:
      return "sampling_failed";
    case kLowSeparation:
      return "low_separation";
  }
  return "sampling_failed";  // unreachable with a valid enum
}

// Constructs baseline by typing pattern to screen, waiting, and sampling
Baseline::Baseline(Board& board, const Pattern& pat) {
  // Type pattern, wait a bit, sample light
  Log.traceln("-- Baseline(board, pattern): start --");

  // Prep: Clear window needed
  board.Type(pat.clear_and_at_sensor);
  board.delay(kDelayToSee);  // not really needed as we wait after next

  // A - (should be A)
  board.Type(pat.a_from_sensor);

  // A - as it will be repeated in real tests (in case above was off)
  board.Type(pat.b_from_a);
  board.Type(pat.a_from_b);
  board.delay(kDelayToSee);
  base_a_ = SampleArraySmall(board, kSamplesToTake);
  min_max_a_ = base_a_.ToMinMax();

  // B, left on screen for the caller to restore
  board.Type(pat.b_from_a);
  board.delay(kDelayToSee);
  base_b_ = SampleArraySmall(board, kSamplesToTake);
  min_max_b_ = base_b_.ToMinMax();

  // The first stream error, as A's would have come first
  bright_fail_ =
      base_a_.bright_fail_ ? base_a_.bright_fail_ : base_b_.bright_fail_;

  // Derive the relations the start message and the sampler read
  ComputeRelations();

  Log.traceln("-- Baseline(board, pattern): end --");
}

void Baseline::RestoreToStart(Board& board, const Pattern& pat) const {
  // A - so we can exit
  board.Type(pat.a_from_b);

  // Final cleanup: Return to Sensor
  board.Type(pat.sensor_from_a);
  board.delay(kDelayToSee);  // Not really needed here, but good cleanup
}

void Baseline::ComputeRelations() {
  // A baseline with no brightness leaves nothing to relate
  if (!min_max_a_ || !min_max_b_) {
    goal_fail_ = GoalFail::kSamplingFailed;
    return;
  }
  const MinMax& a = *min_max_a_;
  const MinMax& b = *min_max_b_;
  overlap_ = a.OverlapInCodes(b);
  separation_ = a.Separation(b);
  direction_ = a < b ? Direction::kIncrease : Direction::kDecrease;

  // Ranges too close to time against advise stopping the run.
  // A short baseline also advises stopping it,
  // as the ranges may have tightened from the lost reads.
  if (overlap_ || separation_ < kSeparationNeeded) {
    goal_fail_ = GoalFail::kLowSeparation;
  } else if (bright_fail_) {
    goal_fail_ = GoalFail::kSamplingFailed;
  }
}

std::optional<CleanedBright> Baseline::BGoal() const {
  // No gap to place a goal in
  if (!min_max_a_ || !min_max_b_ || overlap_) {
    return std::nullopt;
  }
  // Padding of one third the separation,
  // floored by integer division in the subsamples' unit.
  // It's zero only for a gap under 3 units, a fifth of a
  // code, where the goal sits on the B range edge.
  const CleanedBright padding{separation_.value() / 3};
  // The goal sits one padding into the gap, from the inner B range edge.
  return direction_ == Direction::kIncrease ? min_max_b_->min - padding
                                            : min_max_b_->max + padding;
}

void Baseline::SerialPrintA(TltPrint& cdc, bool trailing_comma) const {
  SerialPrintRange(cdc, "bright_a_base_range", min_max_a_, trailing_comma);
}

void Baseline::SerialPrintB(TltPrint& cdc, bool trailing_comma) const {
  SerialPrintRange(cdc, "bright_b_base_range", min_max_b_, trailing_comma);
}

void Baseline::TypeGoalFailReport(Board& board) const {
  if (!goal_fail_) {
    return;
  }
  // The reason, with the stream error behind a failed sampling
  if (*goal_fail_ == GoalFail::kLowSeparation) {
    board.Type("Not enough AB brightness separation: ");
  } else {
    board.Type("Baseline sampling failed");
    if (bright_fail_) {
      board.Type(", ");
      board.Type(WireName(*bright_fail_));
    }
    board.Type(": ");
  }
  // The ranges it judged from
  TypeRange(board, min_max_a_);
  board.Type(" ");
  TypeRange(board, min_max_b_);
  board.Type(". ");
}

}  // namespace typing_latency_tester
