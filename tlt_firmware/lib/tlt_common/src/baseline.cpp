// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "baseline.h"

#include <ArduinoLog.h>

#include "pal/board.h"
#include "report/message.h"
#include "sample/util.h"

namespace typing_latency_tester {
namespace {
/// Delay after typing and before measuring to find normal brightness range
constexpr auto kDelayToSee{400_ms};
/// Samples to take for each of A and B baselines
constexpr auto kSamplesToTake{30};
}  // namespace

// Returns baseline after typing pattern to screen, waiting, and sampling
Baseline::Baseline(Board& board, TltPrint& cdc,
                   impl::MicrosecondsF selected_period,
                   impl::MicrosecondsF start_period, const Pattern& pat)
    : valid(true) {
  // Type pattern, wait a bit, sample light, clear pattern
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
  auto base_a = SampleArraySmall(board, kSamplesToTake);
  min_max_a = base_a.ToMinMax();

  // B
  board.Type(pat.b_from_a);
  board.delay(kDelayToSee);
  auto base_b = SampleArraySmall(board, kSamplesToTake);
  min_max_b = base_b.ToMinMax();

  // Derive relations before reporting so the start message can carry the
  // B goal the sampler will use.
  ComputeRelations();

  // Send base A B brightness, ranges, and B goal to host
  SendStartMsg(board, cdc, selected_period, start_period, pat, base_a, base_b,
               *this);

  // A - so we can exit
  board.Type(pat.a_from_b);

  // Final cleanup: Return to Sensor
  board.Type(pat.sensor_from_a);
  board.delay(kDelayToSee);  // Not really needed here, but good cleanup

  Log.traceln("-- Baseline(board, pattern): end --");
}

void Baseline::ComputeRelations() {
  overlap_ = min_max_a.Overlap(min_max_b);
  separation_ = min_max_a.Separation(min_max_b);
  direction_ =
      min_max_a < min_max_b ? Direction::kIncrease : Direction::kDecrease;
}

CleanedBright Baseline::BGoal() const {
  // Padding of one third the separation,
  // floored by integer division in the sub-samples' unit.
  // It's zero only for a gap under 3 units, a fifth of a
  // code, where the goal sits on the B range edge.
  const CleanedBright padding{separation_.value() / 3};
  // The goal sits one padding into the gap, from the inner B range edge.
  return direction_ == Direction::kIncrease ? min_max_b.min - padding
                                            : min_max_b.max + padding;
}

void Baseline::SerialPrintA(TltPrint& cdc, bool trailing_comma) const {
  cdc.print(R"(    "bright_a_base_range": )");
  min_max_a.SerialPrint(cdc);
  if (trailing_comma) {
    cdc.println(",");
  } else {
    cdc.println();
  }
}

void Baseline::SerialPrintB(TltPrint& cdc, bool trailing_comma) const {
  cdc.print(R"(    "bright_b_base_range": )");
  min_max_b.SerialPrint(cdc);
  if (trailing_comma) {
    cdc.println(",");
  } else {
    cdc.println();
  }
}

void Baseline::TypeShort(Board& board) const {
  min_max_a.TypeShort(board);
  board.Type(" ");
  min_max_b.TypeShort(board);
}

}  // namespace typing_latency_tester
