// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "sampler.h"

#include "board/board.h"
#include "board/log.h"
#include "probe.h"
#include "system/free_memory.h"
#include "util/sample_burst.h"

namespace typing_latency_tester {

bool ThreasholdTester::EnteredFinal(int sensor_val) {
  // If decreasing, swap the signs to simplify the logic
  const auto tgt = increasing ? enter_final : -enter_final;
  const auto val = sensor_val * (increasing ? 1 : -1);
  // Update the count of times consecutively within the target range.
  if (sensor_val >= tgt) {
    ++prior_in_count;
  } else {
    prior_in_count = 0;
  }
  // Return if reliably in it
  return prior_in_count > prior_needed;
}

// === Sampler ===

our::expected<void, bool> Sampler::Run() {
  log.traceln("--- Run start ---");

  // Create probe with sample of patterns A and B brightness ranges.
  probe_ = Probe(pattern_, sensor_pin_);

  // If not enough brightness separation, tell user, return failure.
  if (probe_.min_max_a.Overlap(probe_.min_max_b)) {
    board.type("Not enough brightness separation between A and B: ");
    probe_.TypeShort();
    board.typeln();
    return our::make_unexpected(false);
  }

  log.notice("Separation ok ");
  probe_.SerialShort();
  board.println();

  // Setup for AB
  const auto& pattern = pattern_;
  pattern.AFromSensor();
  pattern.BFromA();
  pattern.AFromB();
  board.delay(impl::Milliseconds(1000));

  // Sanity check brightness is as expected (well, log brightness)
  if (true) {
    board.println("PreA sanity check sample");
    MinMax pre_sample = GetMinMax(sensor_pin_);
    board.print("PreA sample results: ");
    pre_sample.SerialShort();
    board.println();
  }

  // probe.min_max_a.KeyboardPrint();
  // probe.min_max_b.KeyboardPrint();

  // Sample the AB transitions
  auto finished_fn = [](int /*brightness*/) { return false; };
  for (int cycle = 0; cycle < cycles_; ++cycle) {
    // Sample AB
    auto start_us = board.micros();
    pattern.BFromA();
    auto burst = SampleBurstArray(sensor_pin_, start_us, finished_fn);
    samples_ab_two_[cycle] = burst;

    // Reset with a BA transition
    pattern.AFromB();
    board.delay(impl::Milliseconds(1000));
  }

  // Return to center
  pattern.SensorFromA();
  board.delay(impl::Milliseconds(1000));

  return {};
}

void Sampler::Process() {
  // For each cycle, use tester to find when entered final state
  for (auto cycle = 0; cycle < cycles_; ++cycle) {
    const auto& samps = samples_ab_two_[cycle];
    auto tester = ThreasholdTester(probe_.min_max_a, probe_.min_max_b);
    for (auto i = 0; i < samples_max_; ++i) {
      const auto& burst = samps.bursts_[i];
      if (tester.EnteredFinal(burst.Median())) {
        samples_enter_ab_final_[cycle] =
            impl::Milliseconds(burst.Start_us().count() / 1000);
        break;
      }
    }
  }
}

void Sampler::Report() {
  // Serial: Print the data and the latencies
  // Data
  for (int cycle = 0; cycle < cycles_; ++cycle) {
    samples_ab_two_[cycle].Print();
  }
  // Latencies
  board.print("Latencies: ");
  for (int i = 0; i < cycles_; ++i) {
    board.print(samples_enter_ab_final_[i].count());
    board.print(" ");
  }
  board.println();

  // Keyboard: Type out a short summary
  // Latencies
  board.type("Latencies: ");
  for (int i = 0; i < cycles_; ++i) {
    board.type(samples_enter_ab_final_[i].count());
    board.type(" ");
  }
  // Brightness ranges A B from pretest
  board.type(" ");
  board.type("A:");
  probe_.min_max_a.TypeShort();
  board.type(" B:");
  probe_.min_max_b.TypeShort();

  impl::FreeMemorySerialPrint();
}
}  // namespace typing_latency_tester
