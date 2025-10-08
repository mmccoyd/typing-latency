// Manages a list of typing patterns
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_PATTERN_LIST_H_
#define TYPING_LATENCY_SRC_PATTERN_LIST_H_

#include <vector>

#include "pattern.h"

namespace typing_latency_tester {
// Manages the valid test patterns, providing current, advancing to next
//
// Use: Class member of TypingLatencyTester
class PatternList {
 public:
  // Construct with empty patterns list
  PatternList() {}

  // Load and validate patterns in .cpp, logging errors to Serial
  void setup();

  // Return current pattern
  tl::expected<Pattern, bool> Current() const {
    if (!patterns_.empty()) {
      return patterns_[current_];
    } else {
      return tl::unexpected<bool>(false);
    }
  }
  // Cycle to and return next pattern
  tl::expected<Pattern, bool> Next() {
    if (!patterns_.empty()) {
      current_ = (current_ + 1) % patterns_.size();
    }
    return Current();
  }

 private:
  std::vector<Pattern> patterns_ = {};
  int current_ = -1;
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_PATTERN_LIST_H_
