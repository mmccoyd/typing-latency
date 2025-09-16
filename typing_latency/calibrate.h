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
  const int separation(const MinMax &other) {
    int a = other.min - this->max;
    int b = this->min - other.max;
    return std::max({0, a, b});
  }
  // Returns whether value is within the range
  const bool contains(int val) { return min <= val && val <= max; }
};

// The replacement character we should type and check brightness against.
struct ReplaceChar {
public:
  // Finds best char to use. Assumes sensor is positioned on the cursor.
  static ReplaceChar Create(int sensor_pin);

  const char our_char;
  // Min max brightness range char should show as
  const MinMax minmax;

private:
  ReplaceChar(char our_char, MinMax minmax)
      : our_char(our_char), minmax(minmax) {}
};

} // namespace typing_latency_tester
#endif // TYPING_LATENCY_TESTER_CALIBRATE_H_
