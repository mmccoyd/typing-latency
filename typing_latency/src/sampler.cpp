// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "sampler.h"

#include "board/board.h"
#include "board/log.h"
#include "probe.h"
#include "system/free_memory.h"
#include "util/sample_array.h"

namespace typing_latency_tester {

// === Sampler ===

namespace {
constexpr int kSeparationNeeded = 3;
}

our::expected<void, bool> Sampler::Run() {
  log.traceln("--- Run start ---");
  board.println("\nLatency measure start");

  // Create probe with sample of patterns A and B brightness ranges.
  probe_ = Probe(pattern_);

  // If not enough brightness separation, tell user, return failure.
  if (probe_.separation_ < kSeparationNeeded) {
    board.type("Not enough brightness separation between A and B: ");
    probe_.TypeShort();
    board.typeln();
    return our::make_unexpected(false);
  }

  board.print("Separation ok ");
  probe_.SerialShort();
  board.println();

  board.println("Measure latency");

  // Setup for AB
  const auto& pattern = pattern_;
  pattern.AFromSensor();
  pattern.BFromA();
  pattern.AFromB();
  board.delay(impl::Milliseconds(400));

  // Sanity check brightness is as expected (well, log it so it can be checked)
  if (true) {
    board.println("PreA sanity check sample");
    MinMax pre_sample = GetMinMax();
    board.print("PreA sample results: ");
    pre_sample.SerialShort();
    board.println();
    board.delay(impl::Milliseconds(400));
  }

  // Sample the AB transitions
  const auto target_padding = probe_.separation_ / 3;
  for (int cycle = 0; cycle < cycles_; ++cycle) {
    // Sample AB
    auto start_us = board.micros();
    pattern.BFromA();
    // Collect samples, stopping if transition completion detected
    auto samp_array =
        (probe_.direction_ == Direction::kIncrease)
            ? SampleArray(start_us, probe_.min_max_b.min - target_padding,
                          Direction::kIncrease)
            : SampleArray(start_us, probe_.min_max_b.max + target_padding,
                          Direction::kDecrease);
    // Store latency in latencies array, or set to max could have measured
    samples_enter_ab_final_[cycle] = impl::Milliseconds(
        samp_array.has_latency_
            ? samp_array.samples_[samp_array.latency_idx_].Time().count() / 1000
            : samp_array.samples_[0].Time().count() / 1000 +
                  SampleArray::kSamplesMax - 1);
    samples_ab_[cycle] = samp_array;

    // Reset with a BA transition
    pattern.AFromB();
    board.delay(impl::Milliseconds(400));
  }

  // Return to center
  pattern.SensorFromA();
  board.delay(impl::Milliseconds(400));

  return {};
}

void Sampler::Report() {
  board.println("Report");
  board.println("Raw data");
  // Serial: Print the data and the latencies
  board.println();
  // Data
  for (int cycle = 0; cycle < cycles_; ++cycle) {
    samples_ab_[cycle].Print();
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
