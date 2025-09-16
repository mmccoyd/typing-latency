#include "calibrate.h"

#include <algorithm>
#include <array>

#include "Keyboard.h" // Arduino HID lib with Keyboard
#include <Arduino.h>

namespace typing_latency_tester {

// Keys: Fill characters and actions
const char kCharFull = '@';
const char kCharEmpty = ' ';
const int kBackspace = KEY_BACKSPACE;

const int kMeasureCnt = 40;
const int kDelayToSee = 400;

// Measure light range under sensor: cursor or some typed char.
MinMax measure(int sensor_pin) {
  std::array<int, kMeasureCnt> vals;
  for (int i = 0; i < kMeasureCnt; ++i) {
    vals[i] = analogRead(sensor_pin);
    Serial.print(vals[i]);
    Serial.print(" ");
    delay(1);
  };
  Serial.println("");

  MinMax minmax = MinMax(*std::min_element(begin(vals), end(vals)),
                         *std::max_element(begin(vals), end(vals)));
  Serial.print(minmax.min);
  Serial.print("  ");
  Serial.println(minmax.max);

  return minmax;
};

// Returns min max light after typing char to screen and waiting a bit
MinMax MeasureChar(char to_type, int sensor_pin) {
  Keyboard.write(to_type);
  delay(kDelayToSee);
  MinMax minmax = measure(sensor_pin);
  Keyboard.write(KEY_BACKSPACE);
  return minmax;
}

ReplaceChar ReplaceChar::Create(int sensor_pin) {
  //  Starting with sensor over cursor,
  //  measure light of cursor, full, and empty characters
  Serial.println("-- Calibrating replace char --");

  // Measure cursor, full and empty characters
  MinMax light_cursor = measure(sensor_pin);
  MinMax light_full = MeasureChar(kCharFull, sensor_pin);
  MinMax light_empty = MeasureChar(kCharEmpty, sensor_pin);

  // Pick char with greatest separation from cursor
  int sep_empty = light_cursor.separation(light_empty);
  int sep_full = light_cursor.separation(light_full);
  if (sep_empty > sep_full) {
    return ReplaceChar(kCharEmpty, light_empty);
  } else {
    return ReplaceChar(kCharFull, light_full);
  }
}

} // namespace typing_latency_tester
