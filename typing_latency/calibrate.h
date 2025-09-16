#ifndef TYPING_LATENCY_TESTER_CALIBRATE_H_
#define TYPING_LATENCY_TESTER_CALIBRATE_H_

#include <algorithm>

namespace typing_latency_tester {

// Range with min and max values.  (private)
struct MinMax {
  MinMax(int min, int max) : min(min), max(max) {}
  const int min;
  const int max;
  // Returns separation between ranges
  const int Separation(const MinMax &other) {
    const int a = other.min - this->max;
    const int b = this->min - other.max;
    return std::max({0, a, b});
  }
  // Returns whether value is within the range
  const bool Contains(int val) { return this->min <= val && val <= this->max; }
};

// A replacement character we should type and check brightness against.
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

private:
  ReplaceChar(char the_char, MinMax min_max)
      : the_char(the_char), min_max(min_max) {}
};

} // namespace typing_latency_tester
#endif // TYPING_LATENCY_TESTER_CALIBRATE_H_:w
//
