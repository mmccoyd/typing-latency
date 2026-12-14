// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern/pattern_list.h"

#include "pattern/patterns_defined.h"

namespace typing_latency_tester {

// Compile-time guarantee: there is at least one defined pattern.
// So runtime empty-list guards aren't needed in Current()/Next().
static_assert(!patterns::kDefined.empty(), "Pattern list must not be empty");

const Pattern& PatternList::Current() const {
  return *patterns::kDefined[current_];
}

const Pattern& PatternList::Next() {
  // Advance to next, wrapping at the end.
  current_ = (current_ + 1) % patterns::kDefined.size();
  return Current();
}

}  // namespace typing_latency_tester
