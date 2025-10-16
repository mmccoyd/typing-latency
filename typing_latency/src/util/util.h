// Helper utility classes: MinMax, Sample.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UTIL_UTIL_H_
#define TYPING_LATENCY_SRC_UTIL_UTIL_H_

#include <ArduinoLog.h>
#include <Keyboard.h>

#include <algorithm>

namespace typing_latency_tester {

// Brightness and time of a sample
struct Sample {
  int bright;
  int time;

  explicit Sample(int bright = 0, int time = 0) : bright(bright), time(time) {}
};

// Min and max values summarizing some data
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

// Less than means has lower values. Only an easy meaning if non-overlapping.
bool operator<(const MinMax& lhs, const MinMax& rhs);

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_UTIL_UTIL_H_
