//
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_SAMPLER_H_
#define TYPING_LATENCY_SRC_SAMPLER_H_

#include <array>
#include <functional>

#include "probe.h"
#include "system/chrono.h"
#include "system/expected.h"
#include "util/sample.h"
#include "util/sample_burst.h"
#include "util/util.h"

namespace typing_latency_tester {

// Reports if a sample has reached the final state, over a series of calls.
//
// Use: While sampling an XY transition to know when to stop.
class ThreasholdTester {
 public:
  // Assumes blindly that initial and final don't overlap.
  ThreasholdTester(MinMax initial, MinMax final)
      : final(final),
        increasing(initial < final),
        enter_final(increasing ? final.min : final.max) {}

  // If sensor value, given recent history, has reliably entered final window
  bool EnteredFinal(int sensor_val);

 private:
  static const int prior_needed = 5;  // consecutive needed to reliably be in
  const MinMax final;
  const bool increasing;   // final is greater than initial
  const int enter_final;   // value when we enter final
  int prior_in_count = 0;  // consecutive values in final
};

// Measures AB BA transitions, computes post run statistics.
//
// The main
// class TransitionRun {
// public:
//   TransitionRun(const Probe &probe) {}
//
// private:
//   static const int array_max = 5000;
//   std::array<Sample, array_max> samples;
// };

// Prepares for and measures latency (once or many) of AB and BA transitions.
class Sampler {
 public:
  /// Save arguments
  Sampler(const Pattern& pattern,  /// AB pattern to test with
          int sensor_pin)          /// hardware sensor pin
      : pattern_(pattern), sensor_pin_(sensor_pin), probe_() {
    log.noticeln("-- Sampler constructor --");
  }

  static const int samples_max_ = 200;  /// samples per transition
  static const int cycles_ = 5;         /// cycles of AB BA to sample

  // Run multiple AB BA transitions, after finding base ranges
  our::expected<void, bool> Run();
  /// Find latencies
  void Process();
  /// Print to Serial and Keyboard
  void Report();

 private:
  const Pattern& pattern_;
  const int sensor_pin_;
  Probe probe_;
  std::array<impl::Milliseconds, cycles_> samples_ab_start_;
  std::array<impl::Milliseconds, cycles_> enter_ab_final_;
  std::array<std::array<Sample, samples_max_>, cycles_> samples_ab_;
  void PrintLine(int cycle, std::function<int(const Sample&)> get_val);
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_SAMPLER_H_
