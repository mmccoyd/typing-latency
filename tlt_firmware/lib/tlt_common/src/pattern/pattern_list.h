// Available typable latency testing patterns.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_

#include <cstddef>

#include "pattern/pattern.h"

namespace typing_latency_tester {

/// The available typable testing patterns. Provides current, advances to next.
///
/// The patterns are the compile-time constants of `patterns::kDefined`.
/// The returned references are to them,
/// so they remain valid for the lifetime of the program.
class PatternList {
 public:
  PatternList() = default;

  /// Returns current pattern.
  [[nodiscard]] const Pattern& Current() const;

  /// Cycles to and returns next pattern.
  const Pattern& Next();

 private:
  size_t current_ = 0;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERN_LIST_H_
