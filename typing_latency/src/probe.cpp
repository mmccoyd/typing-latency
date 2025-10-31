// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "probe.h"

#include "board/log.h"
#include "util/sample.h"
#include "util/util.h"

namespace typing_latency_tester {
namespace {
/// Delay after typing and before measuring to find normal brightness range
constexpr impl::Milliseconds kDelayToSee{400};

}  // namespace

// Returns probe after typing pattern to screen, waiting, and sampling
Probe::Probe(const Pattern& pat) : valid(true) {
  log.noticeln("-- Sampling to find pattern A B normal ranges --");
  // Type pattern, wait a bit, sample light, clear pattern

  // Prep: Clear window needed
  pat.ClearAndAtSensor();
  board.delay(kDelayToSee);  // not really needed as we wait after next

  // A - (should be A)
  pat.AFromSensor();

  // A - as it will be repeated in real tests (in case above was off)
  pat.BFromA();
  pat.AFromB();
  board.delay(kDelayToSee);
  min_max_a = GetMinMax();

  // B
  pat.BFromA();
  board.delay(kDelayToSee);
  min_max_b = GetMinMax();

  // A - so we can exit
  pat.AFromB();

  // Final cleanup: Return to Sensor
  pat.SensorFromA();
  board.delay(kDelayToSee);  // Not really needed here, but good cleanup

  overlap_ = min_max_a.Overlap(min_max_b);
  separation_ = min_max_a.Separation(min_max_b);
  direction_ =
      min_max_a < min_max_b ? Direction::kIncrease : Direction::kDecrease;
}

void Probe::SerialShort() const {
  min_max_a.SerialShort();
  board.print(" ");
  min_max_b.SerialShort();
}

void Probe::TypeShort() const {
  min_max_a.TypeShort();
  board.type(" ");
  min_max_b.TypeShort();
}

}  // namespace typing_latency_tester
