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

tl::expected<void, PatternError> Pattern::Validate(bool log_serial) const {
  // Get the sequence deltas
  auto clear_and_center = key_delta::GetDelta(clear_and_center_);
  auto b_from_center = key_delta::GetDelta(b_from_center_);
  auto a_from_b = key_delta::GetDelta(a_from_b_);
  auto b_from_a = key_delta::GetDelta(b_from_a_);
  auto center_from_b = key_delta::GetDelta(center_from_b_);

  // Check that Keys are individually valid
  const bool key_fail = !(clear_and_center && b_from_center && a_from_b &&
                          b_from_a && center_from_b);
  if (key_fail) {
    if (log_serial) {
      Serial.print("Error: Pattern ");
      Serial.print(name_);
      Serial.println(" uses a key that isn't modeled.");
    }
    return tl::unexpected<PatternError>(PatternError::UnmodeledKey);
  }

  // Check cursor movement conditions
  const bool clear_fail = *clear_and_center != 0;
  const bool center_fail = *b_from_center + *center_from_b != 0;
  const bool ab_fail = *a_from_b + *b_from_a != 0;

  // Nice error output and return
  if (clear_fail || center_fail || ab_fail) {
    if (log_serial) {
      Serial.print("Error: Pattern '");
      Serial.print(name_);
      Serial.println("' cursor changes aren't balanced.");
    }
    if (clear_fail) {
      if (log_serial) {
        Serial.println("    The clear and center doesn't recenter");
      }
      return tl::unexpected<PatternError>(PatternError::MismatchClearAndCenter);
    }
    if (center_fail) {
      if (log_serial) {
        Serial.println("    The BFromCenter plus CenterFromB drifts.");
      }
      return tl::unexpected<PatternError>(PatternError::MismatchCenterToCenter);
    }
    if (ab_fail) {
      if (log_serial) {
        Serial.println("    The AFromB plus BFromA drifts.");
      }
      return tl::unexpected<PatternError>(PatternError::MismatchAB);
    }
  }

  // Otherwise, it is valid
  return {};
}

}  // namespace typing_latency_tester
