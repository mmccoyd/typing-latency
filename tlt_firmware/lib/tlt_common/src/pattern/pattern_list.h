// Available typable latency testing patterns
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_

#include <tl/expected.h>

#include "pattern.h"

namespace typing_latency_tester {

/// The available typable testing patterns. Provides current, advances to next.
///
/// The pattern table itself lives as a function-local static in the .cpp,
/// so it's constructed on first use rather than at global-static time —
/// see the commentary there. A compile-time check guarantees the table is
/// non-empty, so Current() and Next() can't actually fail.
class PatternList {
 public:
  PatternList() = default;

  /// Return current pattern
  [[nodiscard]] tl::expected<Pattern, bool> Current() const;

  /// Cycle to and return next pattern
  tl::expected<Pattern, bool> Next();

 private:
  int current_ = 0;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_
