// Key sequences to switch between Pattern's A and B sequences on screen.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_H_

#include <utility>

#include "key.h"

namespace typing_latency_tester {

// Key sequences to switch between Pattern's A and B sequences on screen.
//
// Keys might be
//
// -    Printable characters: HID_KEY_A
// -    Movement or editing keys: HID_KEY_BACKSPACE, HID_KEY_ARROW_RIGHT
// -    Each with any active modifiers
class Pattern {
 public:
  /// Construct from sequences of Keys to type.
  Pattern(const char* name, const char* use, Keys clear_and_at_sensor,
          Keys a_from_sensor, Keys b_from_a, Keys a_from_b, Keys sensor_from_a)
      : name_(name),
        use_(use),
        clear_and_at_sensor_(std::move(clear_and_at_sensor)),
        a_from_sensor_(std::move(a_from_sensor)),
        b_from_a_(std::move(b_from_a)),
        a_from_b_(std::move(a_from_b)),
        sensor_from_a_(std::move(sensor_from_a)) {}

  /// Name of the pattern
  [[nodiscard]] const char* Name() const { return name_; }
  /// Use description of the pattern
  [[nodiscard]] const char* Use() const { return use_; }

  // Accessors for the Key sequences.

  [[nodiscard]] Keys GetClearAndAtSensor() const {
    return clear_and_at_sensor_;
  }
  [[nodiscard]] Keys GetAFromSensor() const { return a_from_sensor_; }
  [[nodiscard]] Keys GetBFromA() const { return b_from_a_; }
  [[nodiscard]] Keys GetAFromB() const { return a_from_b_; }
  [[nodiscard]] Keys GetSensorFromA() const { return sensor_from_a_; }

 private:
  const char* name_;
  const char* use_;
  Keys clear_and_at_sensor_;
  Keys a_from_sensor_;
  Keys b_from_a_;
  Keys a_from_b_;
  Keys sensor_from_a_;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_H_
