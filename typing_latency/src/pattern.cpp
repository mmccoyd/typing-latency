// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "pattern.h"

#include <AUnit.h>
#include <Keyboard.h>  // write()

namespace typing_latency_tester {

void Pattern::Type(const Keys& keys) const {
  // Type each key to the keyboard
  for (auto k : keys) {
    Keyboard.write(k);
  }
}

tl::expected<void, PatternError> Pattern::Validate() const {
  // Get the delta results
  auto clear_and_center = key_delta::GetDelta(clear_and_center_);
  auto b_from_center = key_delta::GetDelta(b_from_center_);
  auto a_from_b = key_delta::GetDelta(a_from_b_);
  auto b_from_a = key_delta::GetDelta(b_from_a_);
  auto center_from_b = key_delta::GetDelta(center_from_b_);

  // All Keys are individually valid
  for (auto delta :
       {clear_and_center, b_from_center, a_from_b, b_from_a, center_from_b}) {
    if (!delta) {
      return tl::unexpected<PatternError>(PatternError::UnmodeledKey);
    }
  }
  // Clear and center delta == 0
  if (*clear_and_center != 0) {
    return tl::unexpected<PatternError>(PatternError::MismatchClearAndCenter);
  }
  // Center-to-center delta == 0
  if (*b_from_center + *center_from_b != 0) {
    return tl::unexpected<PatternError>(PatternError::MismatchCenterToCenter);
  }
  // Inner loop delta == 0
  if (*a_from_b + *b_from_a != 0) {
    return tl::unexpected<PatternError>(PatternError::MismatchAB);
  }
  // Otherwise, it is valid
  return {};
}

}  // namespace typing_latency_tester
