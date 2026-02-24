// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "baseline.h"

#include <ArduinoLog.h>

#include "pal/board.h"
#include "util/message.h"
#include "util/util.h"

namespace typing_latency_tester {
namespace {
/// Delay after typing and before measuring to find normal brightness range
constexpr impl::Milliseconds kDelayToSee{400};
/// Samples to take for each of A and B baselines
constexpr auto kSamplesToTake{30};
}  // namespace

// Returns baseline after typing pattern to screen, waiting, and sampling
Baseline::Baseline(Board& board, TltPrint& cdc, float refresh_hz,
                   const Pattern& pat)
    : valid(true) {
  // Type pattern, wait a bit, sample light, clear pattern
  Log.traceln("-- Baseline(board, pattern): start --");

  // Prep: Clear window needed
  pat.ClearAndAtSensor();
  board.delay(kDelayToSee);  // not really needed as we wait after next

  // A - (should be A)
  pat.AFromSensor();

  // A - as it will be repeated in real tests (in case above was off)
  std::ignore = pat.BFromA();  // We just need the brightness, not the times
  pat.AFromB();
  board.delay(kDelayToSee);
  auto base_a = SampleArraySmall(board, kSamplesToTake);
  min_max_a = base_a.ToMinMax();

  // B
  std::ignore = pat.BFromA();  // We  just need the brightness, not the times.
  board.delay(kDelayToSee);
  auto base_b = SampleArraySmall(board, kSamplesToTake);
  min_max_b = base_b.ToMinMax();

  // Send base A B brightness and separation to host
  SendStartMsg(board, cdc, refresh_hz, pat, base_a, base_b, *this);

  // A - so we can exit
  pat.AFromB();

  // Final cleanup: Return to Sensor
  pat.SensorFromA();
  board.delay(kDelayToSee);  // Not really needed here, but good cleanup

  // Set attributes based on ranges
  overlap_ = min_max_a.Overlap(min_max_b);
  separation_ = min_max_a.Separation(min_max_b);
  direction_ =
      min_max_a < min_max_b ? Direction::kIncrease : Direction::kDecrease;
  Log.traceln("-- Baseline(board, pattern): end --");
}

void Baseline::SerialShort(TltPrint& cdc) const {
  cdc.print("[");
  min_max_a.SerialShort(cdc);
  cdc.print(", ");
  min_max_b.SerialShort(cdc);
  cdc.print("]");
}

void Baseline::TypeShort(Board& board) const {
  min_max_a.TypeShort(board);
  board.Type(" ");
  min_max_b.TypeShort(board);
}

}  // namespace typing_latency_tester
