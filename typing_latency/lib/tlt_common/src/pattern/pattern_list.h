// Available latency testing patterns
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_

#include <vector>

#include "pattern.h"

namespace typing_latency_tester {
/// The available latency testing patterns, provides current, advances to next
//
// Use: By TypingLatencyTester
class PatternList {
 public:
  /// Construct with empty patterns list
  PatternList() = default;

  /// Load and validate patterns in .cpp, log errors to Serial
  void Setup();

  /// Return current pattern
  our::expected<Pattern, bool> Current() const {
    if (!patterns_.empty()) {
      return patterns_[current_];
    } else {
      return our::unexpected<bool>(false);
    }
  }

  /// Cycle to, log to Keyboard, and return next pattern
  our::expected<Pattern, bool> Next();

 private:
  std::vector<Pattern> patterns_ = {};
  int current_ = -1;
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_
