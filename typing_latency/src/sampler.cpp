//
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "sampler.h"

#include <Arduino.h>
#include <ArduinoLog.h>
#include <Keyboard.h>

#include "probe.h"

namespace typing_latency_tester {

bool ThreasholdTester::EnteredFinal(int sensor_val) {
  // If decreasing, swap the signs to simplify the logic
  const auto tgt = increasing ? enter_final : -enter_final;
  const auto val = sensor_val * (increasing ? 1 : -1);
  // Update the count of times consecutively within the target range.
  if (sensor_val >= tgt) {
    ++prior_in_count;
  } else {
    prior_in_count = 0;
  }
  // Return if reliably in it
  return prior_in_count > prior_needed;
}

void Sampler::Run() {
  // Create probe with sample of patterns A and B brightness ranges.

  const auto probe = Probe::Create(pattern_, sensor_pin_);

  // If brightness ranges overlap, bail.
  if (probe.min_max_a.Overlap(probe.min_max_b)) {
    Keyboard.print("Not enought separation in patterns' brightness.");
    return;
  }

  Log.noticeln("separation ok");

  // Setup for AB
  const auto* pattern = probe.pattern;
  ThreasholdTester tester = ThreasholdTester(probe.min_max_b, probe.min_max_a);
  pattern->PrePosition();
  delay(1000);

  // Sanity check that we are set properly for start.
  MinMax pre_sample = SampleLight(sensor_pin_);
  Serial.print("PreA sample.");
  pre_sample.SerialPrint();
  Serial.println("");

  // probe.min_max_a.KeyboardPrint();
  // probe.min_max_b.KeyboardPrint();

  // Sample AB
  std::array<Sample, 1000> samples;
  const auto start = millis();
  pattern->CreateA();
  for (auto s : samples) {
    s.bright = analogRead(sensor_pin_);
    s.time = millis();
    Serial.print(String(" ") + s.bright);
    if (tester.EnteredFinal(s.bright)) break;
    delayMicroseconds(500);
  }
  const auto end = millis();
  Serial.println();

  // Post process
  const auto latency = end - start;

  delay(1000);
  pattern->CreateB();
  delay(1000);
  pattern->Restore();

  // Report
  Keyboard.print(String("Latency ") + latency);
}
}  // namespace typing_latency_tester
