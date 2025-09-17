#include "calibrate.h"

#include <algorithm>
#include <array>

#include "Keyboard.h" // Arduino HID lib with Keyboard
#include <Arduino.h>

namespace typing_latency_tester {

// Keys: To type or delete with
const char kCharFull = '@';
const char kCharEmpty = ' ';
const int kBackspace = KEY_BACKSPACE;
// Sampling parameters
const int kSampleCnt = 40;
const int kDelayToSee = 400;

// Private Helpers

// Returns light range sampled under sensor.
MinMax SampleLight(int sensor_pin) {
  // Sample many times, and some logging
  std::array<int, kSampleCnt> light;
  for (int i = 0; i < kSampleCnt; ++i) {
    light[i] = analogRead(sensor_pin);
    Serial.print(light[i]);
    Serial.print(" ");
    delay(1); // wait a little bit
  };
  Serial.println("");
  // Find and return min max, and some logging
  MinMax minmax = MinMax(*std::min_element(begin(light), end(light)),
                         *std::max_element(begin(light), end(light)));
  minmax.SerialPrint();
  Serial.println("");
  return minmax;
};

// Returns min max light after typing char to screen, waiting, and sampling
MinMax SampleChar(char to_type, int sensor_pin) {
  // Type char, wait a bit, sample light, delete char
  Keyboard.write(to_type);
  delay(kDelayToSee);
  MinMax minmax = SampleLight(sensor_pin);
  Keyboard.write(KEY_BACKSPACE);
  delay(kDelayToSee);
  return minmax;
}

// Returns min max light after typing pattern to screen, waiting, and sampling
MinMax SamplePattern(Pattern pat, int sensor_pin) {
  // Type pattern, wait a bit, sample light, clear pattern
  pat.Write();
  delay(kDelayToSee);
  MinMax minmax = SampleLight(sensor_pin);
  pat.Clear();
  delay(kDelayToSee);
  return minmax;
}

// Class creation
// Currently hard coded to do:
//
// ```
// afooXbarz              original with cursor and sensor on X or just before
// a.      fooXbarz       post PreClear with cursor as . on a space character
// a ##### .      fooXbar post Send and measure
// a.      fooXbarz       post Clear and measure
// ```
Pattern Pattern::Create(int sensor_pin) {
  Pattern pat = Pattern(MinMax(0, 0), MinMax(0, 0));
  Serial.println("-- Calibrating replace char --");
  // Sample light from window empty and with pattern
  pat.PreClear(3, 7); // Fix
  MinMax light_pattern = SamplePattern(pat, sensor_pin);
  MinMax light_empty = SampleLight(sensor_pin);

  pat.min_max = light_pattern;
  pat.cursor_min_max = light_empty;
  return pat;
}

void Pattern::PreClear(int left, int width) const {
  // Move to pattern window's left edge, fill with spaces, return to left edge
  for (int i = 0; i < left; ++i) {
    Keyboard.write(KEY_LEFT_ARROW);
  }
  for (int i = 0; i < width; ++i) {
    Keyboard.write(' ');
  }
  for (int i = 0; i < width; ++i) {
    Keyboard.write(KEY_LEFT_ARROW);
  }
}

void Pattern::Write() const {
  // Fill pattern window with a bright pattern
  Keyboard.print(" ##### ");
}

void Pattern::Clear() const {
  for (int i = 0; i < 7; ++i) {
    Keyboard.write(KEY_BACKSPACE);
  }
}

ReplaceChar ReplaceChar::Create(int sensor_pin) {
  Serial.println("-- Calibrating replace char --");
  // Sample light from cursor, full and empty characters
  MinMax light_cursor = SampleLight(sensor_pin);
  MinMax light_full = SampleChar(kCharFull, sensor_pin);
  MinMax light_empty = SampleChar(kCharEmpty, sensor_pin);

  // Pick char with greatest separation from cursor
  int sep_empty = light_cursor.Separation(light_empty);
  int sep_full = light_cursor.Separation(light_full);
  if (sep_empty > sep_full) {
    return ReplaceChar(kCharEmpty, light_empty, light_cursor);
  } else {
    return ReplaceChar(kCharFull, light_full, light_cursor);
  }
}

} // namespace typing_latency_tester
