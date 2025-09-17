#ifndef TYPING_LATENCY_TESTER_CALIBRATE_H_
#define TYPING_LATENCY_TESTER_CALIBRATE_H_

#include <Arduino.h>
#include <Keyboard.h>
#include <algorithm>

namespace typing_latency_tester {

// Range with min and max values.  (private)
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
    // Keyboard.write(min);
    // Keyboard.write(' ');
    // Keyboard.write(max);
    // Keyboard.write(']');
  }
};

// A key sequence we should type and check brightness against.
struct Pattern {
public:
  // Create with best pattern for sensor and screen.
  static Pattern Create(int sensor_pin);

  // PreClear space around the sensor (cursor), from cursor start
  void PreClear(int left, int width) const;
  // Write the pattern
  void Write() const;
  // Clear space around the sensor, from pattern end
  void Clear() const;

  MinMax min_max;
  MinMax cursor_min_max;

private:
  Pattern(MinMax min_max, MinMax cursor_min_max)
      : min_max(min_max), cursor_min_max(cursor_min_max) {}
};

// A key we should type and check brightness against.
//
// Use after creation: `if (our_char.min_max.Contains(seen)) ...`.
struct ReplaceChar {
public:
  // Creates with best char to use. Should start with sensor over cursor.
  static ReplaceChar Create(int sensor_pin);

  // Char with best brightness separation from cursor
  const char the_char;
  // Min max brightness range char should appear as
  const MinMax min_max;
  // Min max brightness range of the cursor
  const MinMax cursor_min_max;

private:
  ReplaceChar(char the_char, MinMax min_max, MinMax cursor_min_max)
      : the_char(the_char), min_max(min_max), cursor_min_max(cursor_min_max) {}
};

} // namespace typing_latency_tester
#endif // TYPING_LATENCY_TESTER_CALIBRATE_H_
