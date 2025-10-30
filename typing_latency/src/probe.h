// Measured A and B baseline brightness ranges from a Pattern.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_PROBE_H_
#define TYPING_LATENCY_SRC_PROBE_H_

#include "pattern/pattern.h"
#include "util/util.h"

namespace typing_latency_tester {

/// Measured A and B baseline brightness ranges from a Pattern.
struct Probe {
 public:
  /// All zeros and marked not valid
  explicit Probe() = default;
  /// Measure and store A and B MinMax ranges
  explicit Probe(const Pattern& pattern, int sensor_pin);
  /// From MinMax values
  explicit Probe(MinMax min_max_a, MinMax min_max_b)
      : valid(true), min_max_a(min_max_a), min_max_b(min_max_b) {}

  void SerialShort() const;
  void TypeShort() const;

  bool valid = false;
  MinMax min_max_a = MinMax(0, 0);  /// brightness
  MinMax min_max_b = MinMax(0, 0);  /// brightness
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_PROBE_H_
