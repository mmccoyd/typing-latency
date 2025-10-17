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
#include "util/chrono.h"
#include "util/sample.h"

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
    samples_ab_start_[cycle] = impl::Milliseconds(millis());
    pattern.BFromA();
    for (auto& s : samples_ab_[cycle]) {
      s.bright = analogRead(sensor_pin_);
      s.time = impl::Milliseconds(millis());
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
        enter_ab_final_[cycle] = samps[i].time;
        break;
      }
    }
  }
}

void Sampler::Report() {
  for (int cycle = 0; cycle < cycles_; ++cycle) {
    auto samps = samples_ab_[cycle];
    our::PrintLine(samps, [](const Sample& s) { return s.bright; }, "light");
    our::PrintLine(samps, [](const Sample& s) { return s.time; }, "time ");
  }
  Serial.print("Latencies: ");
  for (int i = 0; i < cycles_; ++i) {
    Serial.print(enter_ab_final_[i].count());
    Serial.print(" ");
  }
  Serial.println();

  // To Keyboard
  // Latencies
  Keyboard.print("Latencies: ");
  for (int i = 0; i < cycles_; ++i) {
    Keyboard.print(enter_ab_final_[i].count());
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
