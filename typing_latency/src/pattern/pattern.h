// Pattern of keys that switch between some chars A and B on screen
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_PATTERN_PATTERN_H_
#define TYPING_LATENCY_SRC_PATTERN_PATTERN_H_

#include "../util/expected.h"   // our::expected
#include "../util/key_delta.h"  // Key

namespace typing_latency_tester {

// Pattern error return codes when checking Pattern validity
enum class PatternError : uint8_t {
  // A Key used isn't modeled
  UnmodeledKey,
  // The initial ClearAndCenter didn't recenter at the sensor's assumed spot
  MismatchClearAndCenter,
  // BFromCenter plus CenterFromB doesn't return to the same spot
  MismatchCenterToCenter,
  // AFromB plus BFromA drifts instead of returning to its start
  MismatchAB,
};

// Key sequences to type to shift between character sequences A and B on screen
//
// Keys might be
//
// -    Printable chars: 'a'
// -    Keycode chars: KEY_BACKSPACE, KEY_RIGHT_ARROW
//
// Validator checks that the cursor gets the net change that it needs.
//
// When run, these are sent to Print.write which takes a uint_8_t,
//      an unsigned char.
class Pattern {
 public:
  // Construct from vectors of Keys.
  Pattern(const char* name, const char* use, Keys const& clear_and_at_sensor,
          Keys const& a_from_sensor, Keys const& b_from_a, Keys const& a_from_b,
          Keys const& sensor_from_a)
      : name_(name),
        use_(use),
        clear_and_at_sensor_(clear_and_at_sensor),
        a_from_sensor_(a_from_sensor),
        b_from_a_(b_from_a),
        a_from_b_(a_from_b),
        sensor_from_a_(sensor_from_a) {}

  // Validate pattern, logging description of failure to Serial.
  our::expected<void, PatternError> Validate(bool log_serial = false) const;

  const char* Name() const { return name_; }
  const char* Use() const { return use_; }
  void ClearAndAtSensor() const { Type(clear_and_at_sensor_); }
  void AFromSensor() const { Type(a_from_sensor_); }
  void BFromA() const { Type(b_from_a_); }
  void AFromB() const { Type(a_from_b_); }
  void SensorFromA() const { Type(sensor_from_a_); }

 private:
  // Type each key in sequence to Keyboard
  void Type(const Keys& keys) const;

  const char* name_;
  const char* use_;
  const Keys clear_and_at_sensor_;
  const Keys a_from_sensor_;
  const Keys b_from_a_;
  const Keys a_from_b_;
  const Keys sensor_from_a_;
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_PATTERN_PATTERN_H_
