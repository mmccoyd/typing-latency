#include "probe.h"

#include <algorithm>
#include <array>

#include <Arduino.h>

#include "pattern.h"
#include "util.h"

// Sampling parameters
const int kSampleCnt = 40;
const int kDelayToSee = 400;

// == Private Helpers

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

// Returns probe after typing pattern to screen, waiting, and sampling
Probe MeasurePattern(Pattern *pat, int sensor_pin) {
  // Type pattern, wait a bit, sample light, clear pattern
  pat->PrePositionCursor();
  delay(kDelayToSee); // Not really needed here
  // Pattern A
  pat->CreateA();
  delay(kDelayToSee);
  MinMax minmax_a = SampleLight(sensor_pin);
  // Pattern B
  pat->CreateB();
  delay(kDelayToSee);
  MinMax minmax_b = SampleLight(sensor_pin);
  // Restore
  pat->RestoreCursor();
  delay(kDelayToSee); // Not really needed here

  return Probe(minmax_a, minmax_b, pat);
}

// == Core class

Probe Probe::Create(int sensor_pin) {
  Serial.println("-- Calibrating replace char --");

  // Measure brightness differences within various patterns
  // For pat in patterns..., measure and create probe.
  Pattern *pat = new PatternHash();
  Probe probe1 = MeasurePattern(pat, sensor_pin);

  // Pick best probe

  // Return
  return probe1;
}
