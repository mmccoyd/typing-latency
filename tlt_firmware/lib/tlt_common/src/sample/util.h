// Helper utility class MinMax and enum Direction.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_UTIL_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_UTIL_H_

#include <algorithm>
#include <cstdint>

#include "data_types.h"
#include "pal/board.h"
#include "pal/print.h"

namespace typing_latency_tester {

/// For whether brightness is expected to increase or decrease.
enum class Direction : uint8_t { kIncrease, kDecrease };

/// Min and max of the subsamples a baseline saw, in their unit.
///
/// In that unit, the range and the goal it pads compare with what the
/// crossing wait sees.
/// The prints round to whole codes.
struct MinMax {
  MinMax() = default;
  constexpr MinMax(CleanedBright min, CleanedBright max) : min(min), max(max) {}
  MinMax(const MinMax& other) = default;
  MinMax& operator=(const MinMax& other) = default;

  CleanedBright min;
  CleanedBright max;

  /// Returns separation between ranges.
  [[nodiscard]] constexpr CleanedBright Separation(const MinMax& other) const {
    auto ab = other.min - max;
    auto ba = min - other.max;
    return std::max({CleanedBright{0}, ab, ba});
  }
  /// Returns whether value is within the range.
  [[nodiscard]] constexpr bool Contains(CleanedBright val) const {
    return min <= val && val <= max;
  }

  /// Whether the ranges overlap or touch once rounded to whole codes.
  ///
  /// Whole codes are how the wire and the user see them.
  /// Ranges a fraction of a code apart might still round onto each other,
  /// so this may still return as overlapping when `Separation` isn't zero.
  [[nodiscard]] bool OverlapInCodes(const MinMax& other) const {
    return RoundedToCodes().Separation(other.RoundedToCodes()) ==
           CleanedBright{0};
  }

  /// The range with each edge rounded to a whole code, as the wire prints.
  ///
  /// In the subsamples' unit still, so it compares with other ranges.
  [[nodiscard]] MinMax RoundedToCodes() const;

  /// Prints to a serial as { "min": 15, "max": 20 }, in whole codes.
  void SerialPrint(TltPrint& output) const;
  /// Prints to keyboard, in whole codes.
  void TypeShort(Board& board) const;
};

/// Less-than means has lower values. Only an easy meaning if non-overlapping.
bool operator<(const MinMax& lhs, const MinMax& rhs);

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLE_UTIL_H_
