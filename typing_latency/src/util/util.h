// Helper utility classes: MinMax.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UTIL_UTIL_H_
#define TYPING_LATENCY_SRC_UTIL_UTIL_H_

#include <ArduinoLog.h>
#include <Keyboard.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstring>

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
  void SerialPrint() const { Log.notice("MinMax[%d %d]", min, max); }
  // Prints to keyboard
  void KeyboardPrint() const {
    Keyboard.print(String("MinMax[") + min + String(" ") + max + String("]"));
  }
  void KeyboardShort() const {
    Keyboard.print(String("[") + min + String(" ") + max + String("]"));
  }
};

/// Less-than means has lower values. Only an easy meaning if non-overlapping.
bool operator<(const MinMax& lhs, const MinMax& rhs);

namespace our {

/// Serial print a line of values, space delimited: "label: xxx  yy zzz   w\n"
template <typename C, typename F>
static void PrintLine(C container,  // with Samples or SampleBursts
                      F get_val,    /// returns value based on index
                      const char* row_label = "") {  /// label for the row
  const int kValueWidth = 3;
  if (strlen(row_label)) {
    Serial.print(row_label);
    Serial.print(": ");
  }
  // Print all values
  std::array<char, kValueWidth + 1> buff;
  for (auto& s : container) {
    // Format for width and leading spaces
    const auto val = get_val(s);
    std::snprintf(buff.data(), buff.size(), "%*d", kValueWidth, val);
    Serial.print(buff.data());
    Serial.print(" ");
  }
  Serial.println();
}
}  // namespace our
}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_UTIL_UTIL_H_
