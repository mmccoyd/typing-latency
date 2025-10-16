// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "sampler.h"

#include <Arduino.h>
#include <ArduinoLog.h>
#include <Keyboard.h>

#include <cstdio>
#include <functional>
#include <new>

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

our::expected<void, bool> Sampler::Run() {
  // Create probe with sample of patterns A and B brightness ranges.
  probe_ = Probe(pattern_, sensor_pin_);

  // If brightness ranges overlap, bail.
  if (probe_.min_max_a.Overlap(probe_.min_max_b)) {
    Keyboard.print("Not enough separation in pattern brightness.");
    return our::make_unexpected(false);
  }

  Log.noticeln("separation ok");

  // Setup for AB
  const auto& pattern = pattern_;
  pattern.AFromSensor();
  pattern.BFromA();
  pattern.AFromB();
  delay(1000);

  // Sanity check that we are set properly for start.
  if (true) {
    Serial.print("PreA sanity check sample");
    MinMax pre_sample = SampleLight(sensor_pin_);
    Serial.print("PreA sample results: ");
    pre_sample.SerialPrint();
    Serial.println();
  }

  // probe.min_max_a.KeyboardPrint();
  // probe.min_max_b.KeyboardPrint();

  for (int cycle = 0; cycle < cycles_; ++cycle) {
    // Sample AB
    samples_ab_start_[cycle] = millis();
    pattern.BFromA();
    for (auto& s : samples_ab_[cycle]) {
      s.bright = analogRead(sensor_pin_);
      s.time = millis();
      delayMicroseconds(1000);
    }
    // Sample BA
    pattern.AFromB();
    delay(1000);
  }

  // Return to center
  pattern.SensorFromA();
  delay(1000);

  return {};
}

void Sampler::Process() {
  // For each run
  for (auto cycle = 0; cycle < cycles_; ++cycle) {
    const auto start = samples_ab_start_[cycle];
    auto& samps = samples_ab_[cycle];

    // Convert times to time deltas
    for (auto& s : samps) {
      s.time -= start;
    }

    // Find when enter final brightness
    auto tester = ThreasholdTester(probe_.min_max_a, probe_.min_max_b);
    for (auto i = 0; i < samples_max_; ++i) {
      if (tester.EnteredFinal(samps[i].bright)) {
        left_ab_start_[cycle] = samps[i].time;
        break;
      }
    }
  }
}

// Serial print line of values: first ten plus last ten
template <typename F>
static void print_line_first_last(
    F get_val,        /// returns value based on index
    int index_end) {  /// one past last valid index
  // First ten values
  for (int i = 0; i < 10; ++i) {
    Serial.print(get_val(i));
    Serial.print(" ");
  }
  Serial.print("   <>   ");
  // Last ten values
  for (int i = index_end - 10; i < index_end; ++i) {
    Serial.print(get_val(i));
    Serial.print(" ");
  }
  Serial.println();
}

// Serial print line of values: all values
template <typename F>
static void print_line_all(F get_val,        /// returns value based on index
                           int index_end) {  /// one past last valid index
  char buff[4];
  // Print all values
  for (int i = 0; i < index_end; ++i) {
    const int val = get_val(i);
    snprintf(buff, sizeof(buff), "%3d", val);
    Serial.print(buff);
    Serial.print(" ");
  }
  Serial.println();
}

void Sampler::Report() {
  for (int cycle = 0; cycle < cycles_; ++cycle) {
    auto samps = samples_ab_[cycle];

    Serial.print("Light ");
    print_line_all([&](int i) { return samples_ab_[cycle][i].bright; },
                   samples_max_);
    Serial.print("Time  ");
    print_line_all([&](int i) { return samples_ab_[cycle][i].time; },
                   samples_max_);
  }
  Serial.print("Latencies: ");
  for (int i = 0; i < cycles_; ++i) {
    Serial.print(left_ab_start_[i]);
    Serial.print(" ");
  }
  Serial.println();

  // To Keyboard
  // Latencies
  Keyboard.print("Latencies: ");
  for (int i = 0; i < cycles_; ++i) {
    Keyboard.print(left_ab_start_[i]);
    Keyboard.print(" ");
  }
  // Brightness ranges A B from pretest
  Keyboard.print(" ");
  Keyboard.print("A:");
  probe_.min_max_a.KeyboardShort();
  Keyboard.print(" B:");
  probe_.min_max_b.KeyboardShort();
}
}  // namespace typing_latency_tester
