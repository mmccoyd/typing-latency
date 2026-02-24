// Helper utility classes: MinMax.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_UTIL_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_UTIL_H_

#include <algorithm>
#include <cstdint>

#include "pal/board.h"
#include "pal/print.h"

namespace typing_latency_tester {

/// For whether brightness is expected to increase or decrease.
enum class Direction : uint8_t { kIncrease, kDecrease };

/// Min and max light values summarizing some data
struct MinMax {
  MinMax(int min, int max) : min(min), max(max) {}
  MinMax(const MinMax& other) = default;
  MinMax& operator=(const MinMax& other) = default;

  int min;
  int max;

  // Returns separation between ranges
  [[nodiscard]] int Separation(const MinMax& other) const {
    auto ab = other.min - max;
    auto ba = min - other.max;
    return std::max({0, ab, ba});
  }
  // Returns whether value is within the range
  [[nodiscard]] bool Contains(int val) const {
    return min <= val && val <= max;
  }

  [[nodiscard]] bool Overlap(const MinMax& other) const {
    return Separation(other) == 0;
  }

  // Prints to a serial as "MinMax[min, max]"
  void SerialPrint(TltPrint& output) const;
  /// Prints to a serial as "[min max]"
  void SerialShort(TltPrint& output) const;
  // Prints to keyboard
  void TypeShort(Board& board) const;
};

/// Less-than means has lower values. Only an easy meaning if non-overlapping.
bool operator<(const MinMax& lhs, const MinMax& rhs);

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_UTIL_H_
