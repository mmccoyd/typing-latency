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
    Serial.print(String(" ") + light[i]);
    delay(1); // wait a little bit
  };
  Serial.println("");
  // Find and return min max, and some logging
  MinMax minmax = MinMax(*std::min_element(begin(light), end(light)),
                         *std::max_element(begin(light), end(light)));
  Serial.println(String("Range: ") + minmax.min + String("  ") + minmax.max);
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

// Class creation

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
    return ReplaceChar(kCharEmpty, light_empty);
  } else {
    return ReplaceChar(kCharFull, light_full);
  }
}

} // namespace typing_latency_tester
