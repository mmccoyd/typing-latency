// Pattern with measured A and B baseline brightness ranges.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_PROBE_H_
#define TYPING_LATENCY_SRC_PROBE_H_

#include "pattern/pattern.h"
#include "util/util.h"

namespace typing_latency_tester {

// Take a fixed set of samples as a baseline or check.
MinMax SampleLight(int sensor_pin);

// Pattern with measured A and B baseline brightness ranges.
struct Probe {
 public:
  // Factory creates
  static Probe Create(const Pattern& pattern, int sensor_pin);

  const Pattern& pattern;
  const MinMax min_max_a;
  const MinMax min_max_b;

  // private:
  Probe(MinMax min_max_a, MinMax min_max_b, const Pattern& pattern)
      : min_max_a(min_max_a), min_max_b(min_max_b), pattern(pattern) {}
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_PROBE_H_
