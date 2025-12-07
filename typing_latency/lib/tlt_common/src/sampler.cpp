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
  log::traceln("--- Run start ---");
  board.println("\nLatency measure start");

  // Create probe with sample of patterns A and B brightness ranges.
  probe_ = Probe(sensor_, pattern_);

  // If not enough brightness separation, tell user, return failure.
  if (probe_.separation_ < kSeparationNeeded) {
    board.type("Not enough brightness separation between A and B: ");
    probe_.TypeShort();
    board.type("\n");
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

  // Sanity check brightness is as expected (well, log it so it can be
  // checked)
  if (true) {
    board.println("PreA sanity check sample");
    auto sample_array = SampleArraySmall(sensor_, 10);
    MinMax pre_sample = sample_array.ToMinMax();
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
            ? SampleArrayLarge(sensor_, start_us,
                               probe_.min_max_b.min - target_padding,
                               Direction::kIncrease)
            : SampleArrayLarge(sensor_, start_us,
                               probe_.min_max_b.max + target_padding,
                               Direction::kDecrease);
    // Store latency in latencies array
    sample_last_ = samp_array;
    latencies_[cycle] = samp_array.latency_;

    // Reset with a BA transition
    pattern.AFromB();
    board.delay(impl::Milliseconds(400));
  }

  // Return to center
  pattern.SensorFromA();
  board.delay(impl::Milliseconds(400));

  impl::FreeMemorySerialPrint();

  return {};
}

}  // namespace typing_latency_tester
