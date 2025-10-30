// Helper utility classes: MinMax.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UTIL_UTIL_H_
#define TYPING_LATENCY_SRC_UTIL_UTIL_H_

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>

#include "../board/board.h"
#include "../board/log.h"

namespace typing_latency_tester {

/// Min and max light values summarizing some data
struct MinMax {
  MinMax(int min, int max) : min(min), max(max) {}
  MinMax(const MinMax& other) = default;
  MinMax& operator=(const MinMax& other) = default;

  int min;
  int max;

  // Returns separation between ranges
  int Separation(const MinMax& other) const {
    auto ab = other.min - max;
    auto ba = min - other.max;
    return std::max({0, ab, ba});
  }
  // Returns whether value is within the range
  bool Contains(int val) const { return min <= val && val <= max; }

  // If there is any overlap between this and other.
  bool Overlap(const MinMax& other) const {
    if (min == other.min) {
      return true;
    }
    if (min < other.min) {
      return max >= other.min;
    }
    return min <= other.max;
  }

  // Prints to serial
  void SerialPrint() const { log.notice("MinMax[%d %d]", min, max); }
  /// Prints to serial as "[min max]"
  void SerialShort() const;
  // Prints to keyboard
  void KeyboardType() const {
    board.type("MinMax[");
    board.type(min);
    board.type(" ");
    board.type(max);
    board.typeln("]");
  }
  void KeyboardShort() const {
    board.type("[");
    board.type(min);
    board.type(" ");
    board.type(max);
    board.type("]");
  }
};

/// Less-than means has lower values. Only an easy meaning if non-overlapping.
bool operator<(const MinMax& lhs, const MinMax& rhs);

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_UTIL_UTIL_H_
