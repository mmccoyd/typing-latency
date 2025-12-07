// Measured A and B baseline brightness ranges from a Pattern.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_PROBE_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_PROBE_H_

#include "board/sensor.h"
#include "pattern/pattern.h"
#include "util/util.h"

namespace typing_latency_tester {

/// Measured A and B baseline brightness ranges from a Pattern.
struct Probe {
 public:
  /// All zeros and marked not valid
  explicit Probe() = default;
  /// Measure and store A and B MinMax ranges
  explicit Probe(Sensor& sensor, const Pattern& pattern);
  /// From MinMax values
  explicit Probe(MinMax min_max_a, MinMax min_max_b)
      : valid(true), min_max_a(min_max_a), min_max_b(min_max_b) {}

  void SerialShort() const;
  void TypeShort() const;

  bool valid = false;
  MinMax min_max_a = MinMax(0, 0);  /// Brightness
  MinMax min_max_b = MinMax(0, 0);  /// Brightness

  bool overlap_ = true;  /// Ranges overlap
  Direction direction_ =
      Direction::kIncrease;  /// Direction of change from A to B
  int separation_ = 0;       /// Size of range between A and B
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_PROBE_H_
