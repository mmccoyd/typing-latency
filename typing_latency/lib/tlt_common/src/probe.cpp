// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "probe.h"

#include "util/sample_array.h"
#include "util/util.h"

namespace typing_latency_tester {
namespace {
/// Delay after typing and before measuring to find normal brightness range
constexpr impl::Milliseconds kDelayToSee{400};
/// Samples to take for each of A and B baselines
constexpr auto kSamplesToTake{30};
}  // namespace

// Send start message to host, with base A and B samples and separation
void send_start_yaml(const SampleArraySmall& base_a,
                     const SampleArraySmall& base_b, const Probe& probe,
                     const Pattern& pattern) {
  board.println("\n---");
  board.println("type: start");
  board.print("pattern: ");
  board.println(pattern.Name());
  base_a.PrintBright("base-a-bright");
  base_b.PrintBright("base-b-bright");
  board.print("Separation: ");
  probe.SerialShort();
  board.println();
  board.println("...");
}

// Returns probe after typing pattern to screen, waiting, and sampling
Probe::Probe(const Sensor& sensor, const Pattern& pat) : valid(true) {
  // Type pattern, wait a bit, sample light, clear pattern
  log::traceln("-- Probe(sensor, pattern): start --");

  // Prep: Clear window needed
  pat.ClearAndAtSensor();
  board.delay(kDelayToSee);  // not really needed as we wait after next

  // A - (should be A)
  pat.AFromSensor();

  // A - as it will be repeated in real tests (in case above was off)
  pat.BFromA();
  pat.AFromB();
  board.delay(kDelayToSee);
  auto base_a = SampleArraySmall(sensor, kSamplesToTake);
  min_max_a = base_a.ToMinMax();

  // B
  pat.BFromA();
  board.delay(kDelayToSee);
  auto base_b = SampleArraySmall(sensor, kSamplesToTake);
  min_max_b = base_b.ToMinMax();

  // Send base A B brightness and separation to host
  send_start_yaml(base_a, base_b, *this, pat);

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
  log::traceln("-- Probe(sensor, pattern): end --");
}

void Probe::SerialShort() const {
  board.print("[");
  min_max_a.SerialShort();
  board.print(", ");
  min_max_b.SerialShort();
  board.print("]");
}

void Probe::TypeShort() const {
  min_max_a.TypeShort();
  board.type(" ");
  min_max_b.TypeShort();
}

}  // namespace typing_latency_tester
