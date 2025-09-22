#ifndef TYPING_LATENCY_UTIL_H_
#define TYPING_LATENCY_UTIL_H_

#include <algorithm>

// #include <Arduino.h>
#include <Keyboard.h>

// Brightness measurement with time
struct Sample {
  int bright;
  int time;

  Sample(int bright = 0, int time = 0) : bright(bright), time(time) {}
};

// Range with min and max values.
struct MinMax {
  MinMax(int min, int max) : min(min), max(max) {}
  MinMax(const MinMax &other) = default;
  MinMax &operator=(const MinMax &other) = default;

  int min;
  int max;

  // Returns separation between ranges
  int Separation(const MinMax &other) const {
    int a = other.min - max;
    int b = min - other.max;
    return std::max({ 0, a, b });
  }
  // Returns whether value is within the range
  bool Contains(int val) const {
    return min <= val && val <= max;
  }

  // If there is any overlap between this and other.
  bool Overlap(const MinMax &other) const {
    if (min == other.min) {
      return true;
    }
    if (min < other.min) {
      return max >= other.min;
    }
    return min <= other.max;
  }

  // Prints to serial
  void SerialPrint() const {
    Serial.print("MinMax[");
    Serial.print(min);
    Serial.print(" ");
    Serial.print(max);
    Serial.print("]");
  }
  // Prints to keyboard
  void KeyboardPrint() const {
    Keyboard.print(String("MinMax[") + min + String(" ") + max + String("]"));
  }
};

// Less than means has lower values. Only an easy meaning if non-overlapping.
bool operator<(const MinMax &lhs, const MinMax &rhs);

#endif  // TYPING_LATENCY_UTIL_H_
