//
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_SAMPLER_H_
#define TYPING_LATENCY_SRC_SAMPLER_H_

#include <array>

#include "probe.h"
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

// Measures one XY transition, computes post run statistics.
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
  //
  Sampler(const Pattern* pattern, int sensor_pin)
      : pattern_(pattern), sensor_pin_(sensor_pin) {}

  // Find base ranges, run multiple AB BA transitions, report.
  void Run();

 private:
  const Pattern* pattern_;
  const int sensor_pin_;
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_SAMPLER_H_
