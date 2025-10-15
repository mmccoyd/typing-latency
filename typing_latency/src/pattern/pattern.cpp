// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "pattern.h"

#include <AUnit.h>
#include <Keyboard.h>  // write()
#include <Print.h>

namespace typing_latency_tester {

void Pattern::Type(const Keys& keys) const {
  // Type each key to the keyboard
  for (auto k : keys) {
    Keyboard.write(k);
  }
}

our::expected<void, PatternError> Pattern::Validate(bool log_serial) const {
  // Get the sequence deltas
  auto clear_and_at_sensor = key_delta::GetDelta(clear_and_at_sensor_);
  auto a_from_sensor = key_delta::GetDelta(a_from_sensor_);
  auto b_from_a = key_delta::GetDelta(b_from_a_);
  auto a_from_b = key_delta::GetDelta(a_from_b_);
  auto sensor_from_a = key_delta::GetDelta(sensor_from_a_);

  // Check that Keys are individually valid
  const bool key_fail = !(clear_and_at_sensor && a_from_sensor && b_from_a &&
                          a_from_b && sensor_from_a);
  if (key_fail) {
    if (log_serial) {
      Serial.print("Error: Pattern ");
      Serial.print(name_);
      Serial.println(" uses a key that isn't modeled.");
    }
    return our::make_unexpected(PatternError::UnmodeledKey);
  }

  // Check cursor movement conditions
  const bool clear_fail = *clear_and_at_sensor != 0;
  const bool center_fail = *a_from_sensor + *sensor_from_a != 0;
  const bool ab_fail = *b_from_a + *a_from_b != 0;

  // Nice error output and return
  if (clear_fail || center_fail || ab_fail) {
    if (log_serial) {
      Serial.print("Error: Pattern '");
      Serial.print(name_);
      Serial.println("' cursor changes aren't balanced.");
    }
    if (clear_fail) {
      if (log_serial) {
        Serial.println("    The clear and at sensor doesn't realign");
      }
      return our::make_unexpected(PatternError::MismatchClearAndCenter);
    }
    if (center_fail) {
      if (log_serial) {
        Serial.println("    The AFromSensor plus SensorFromA drifts.");
      }
      return our::make_unexpected(PatternError::MismatchCenterToCenter);
    }
    if (ab_fail) {
      if (log_serial) {
        Serial.println("    The BFromA plus AFromB drifts.");
      }
      return our::make_unexpected(PatternError::MismatchAB);
    }
  }

  // Otherwise, it is valid
  return {};
}

}  // namespace typing_latency_tester
