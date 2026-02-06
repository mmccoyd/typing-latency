// Measured A and B baseline brightness ranges from a Pattern, possibly logged
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BASELINE_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BASELINE_H_

#include <Print.h>

#include "pal/sensor.h"
#include "pattern/pattern.h"
#include "util/util.h"

namespace typing_latency_tester {

/// A test's baseline A and B brightness MinMax ranges from a Pattern.
struct Baseline {
 public:
  /// Zeros and flagged not valid
  explicit Baseline() = default;

  /// Measure A and B baseline brightness and start test by logging to host
  explicit Baseline(Print& output, const Sensor& sensor,
                    const Pattern& pattern);

  /// From values
  explicit Baseline(MinMax min_max_a, MinMax min_max_b)
      : valid(true), min_max_a(min_max_a), min_max_b(min_max_b) {}

  /// Print to USB serial
  void SerialShort(Print& cdc) const;
  /// Print to keyboard
  void TypeShort() const;

  // Data

  bool valid = false;
  MinMax min_max_a = MinMax(0, 0);  /// Brightness
  MinMax min_max_b = MinMax(0, 0);  /// Brightness

  // Data relation

  bool overlap_ = true;  /// Ranges overlap
  Direction direction_ =
      Direction::kIncrease;  /// Direction of change from A to B
  int separation_ = 0;       /// Size of range between A and B
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BASELINE_H_
