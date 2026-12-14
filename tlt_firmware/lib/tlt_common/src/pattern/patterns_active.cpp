// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern/patterns_active.h"

#include "config.h"

namespace typing_latency_tester {

const Pattern& PatternsActive::Current() const {
  return *kPatternsActive[current_];
}

const Pattern& PatternsActive::Next() {
  // Advance to next, wrapping at the end.
  current_ = (current_ + 1) % kPatternsActive.size();
  return Current();
}

}  // namespace typing_latency_tester
