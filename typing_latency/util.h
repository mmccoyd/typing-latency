#ifndef TYPING_LATENCY_UTIL_H_
#define TYPING_LATENCY_UTIL_H_

#include <algorithm>

// #include <Arduino.h>
#include <Keyboard.h>

// Range with min and max values.
struct MinMax {
  MinMax(int min, int max) : min(min), max(max) {}
  MinMax(const MinMax &other) = default;
  MinMax &operator=(const MinMax &other) = default;

  int min;
  int max;

  // Returns separation between ranges
  int Separation(const MinMax &other) const {
    int a = other.min - this->max;
    int b = this->min - other.max;
    return std::max({0, a, b});
  }
  // Returns whether value is within the range
  bool Contains(int val) const { return this->min <= val && val <= this->max; }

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

#endif // TYPING_LATENCY_UTIL_H_
