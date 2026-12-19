// Active patterns and which of them is current.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERNS_ACTIVE_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERNS_ACTIVE_H_

#include <cstddef>

#include "pattern/pattern.h"

namespace typing_latency_tester {

/// The current pattern among the active ones of `kPatternsActive`.
///
/// Starts at the first active pattern.
/// The patterns are compile-time constants,
/// so a returned reference stays valid for the life of the program.
class PatternsActive {
 public:
  /// Returns the current pattern.
  [[nodiscard]] const Pattern& Current() const;

  /// Advances to the next active pattern, wrapping at the end, and returns it.
  [[nodiscard]] const Pattern& Next();

 private:
  /// Index into `kPatternsActive` of the current pattern.
  size_t current_ = 0;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERNS_ACTIVE_H_
