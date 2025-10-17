// Pattern with measured A and B baseline brightness ranges.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_PROBE_H_
#define TYPING_LATENCY_SRC_PROBE_H_

#include "pattern/pattern.h"
#include "util/util.h"

namespace typing_latency_tester {

/// Pattern with measured A and B baseline brightness ranges.
struct Probe {
 public:
  explicit Probe() : valid(false) {}
  explicit Probe(MinMax min_max_a, MinMax min_max_b)
      : valid(true), min_max_a(min_max_a), min_max_b(min_max_b) {}

  /// Measures min max and creates
  explicit Probe(const Pattern& pattern, int sensor_pin);

  bool valid;
  MinMax min_max_a = MinMax(0, 0);  /// Milliseconds
  MinMax min_max_b = MinMax(0, 0);  /// Milliseconds
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_PROBE_H_
