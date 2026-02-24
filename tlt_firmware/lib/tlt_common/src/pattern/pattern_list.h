// Available latency testing patterns
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_

#include <vector>

#include "pal/board.h"
#include "pattern.h"

namespace typing_latency_tester {
/// The available latency testing patterns. Provides current, advances to next.
class PatternList {
 public:
  /// Construct with board and patterns list
  ///
  /// The board argument is for typing and capturing time of queuing
  /// and acknowledge of key reports.
  PatternList(Board& board);

  /// Return current pattern
  [[nodiscard]] our::expected<Pattern, bool> Current() const {
    if (!patterns_.empty()) {
      return patterns_[current_];
    } else {
      return our::unexpected<bool>(false);
    }
  }

  /// Cycle to, log to Keyboard, and return next pattern
  our::expected<Pattern, bool> Next();

 private:
  Board& board_;
  std::vector<Pattern> patterns_ = {};
  int current_ = -1;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_
