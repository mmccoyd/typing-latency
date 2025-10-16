// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "typing_latency_tester.h"

#include <ArduinoLog.h>

#include <array>

#include "pattern/pattern.h"
#include "sampler.h"
#include "util/expected.h"
#include "util/sample.h"

namespace typing_latency_tester {

const auto kMetricsBurstsInArray = 30;
const auto kMetricsSamplesPerBurst = 7;
const auto kMetricsSampleDelayMicros = 50;

void HardwareReport(int sensor_pin) {
  Serial.println("== Hardware metrics begin ==");

  // Milliseconds now
  Serial.print("Millis: ");
  Serial.println(millis());

  // Print line time
  for (auto i = 0; i < 2; ++i) {
    auto micros_pre = micros();
    Serial.print("Micros: ");
    Serial.println(micros());
    auto micros_post = micros();
    Serial.print("Get micros and print above line (μs): ");
    Serial.println(micros_post - micros_pre);
  }

  {
    // Microsecond call gaps
    const auto kMicroSampleCount = 10;
    std::array<uint32_t, kMicroSampleCount> micro_samples;
    // Query the time and store
    auto micros_pre = micros();
    for (auto i = 0; i < kMicroSampleCount; ++i) {
      micro_samples[i] = micros();
    }
    auto micros_post = micros();
    // Total time
    Serial.print("Do ");
    Serial.print(kMicroSampleCount);
    Serial.print(" micros() readings into array (μs): ");
    Serial.println(micros_post - micros_pre);
    // Gap times
    Serial.print("Gaps between micros() (μs): ");
    auto prior = micro_samples[0];
    for (auto i = 1; i < kMicroSampleCount; ++i) {
      Serial.print(micro_samples[i] - prior);
      Serial.print(" ");
      prior = micro_samples[i];
    }
    Serial.println();
  }

  // Sensor raw data
  {
    const auto kSampleCount = 100;
    std::array<Sample, kSampleCount> samples;
    auto micros_pre = micros();
    // Query the sensor and store
    for (auto i = 0; i < kSampleCount; ++i) {
      samples[i] = get_sample_micros(sensor_pin);
    }
    auto micros_post = micros();
    // Total time
    Serial.print("Do ");
    Serial.print(kSampleCount);
    Serial.print(" sensor readings into array (μs): ");
    Serial.println(micros_post - micros_pre);
    // Gap times
    Serial.print("Gaps between sensor readings (μs): ");
    auto prior = samples[0].time;
    for (auto i = 1; i < kSampleCount; ++i) {
      Serial.print(samples[i].time - prior);
      Serial.print(" ");
      prior = samples[i].time;
    }
    Serial.println();
    // Readings
    Serial.print("Sensor readings: ");
    for (auto i = 0; i < kSampleCount; ++i) {
      Serial.print(samples[i].bright);
      Serial.print(" ");
    }
    Serial.println();
  }

  {  // Sample bursts
    auto start_millis = millis();
    auto bursts_array =
        SampleBurstArray<kMetricsSamplesPerBurst, kMetricsBurstsInArray>(
            sensor_pin, kMetricsSampleDelayMicros);
    bursts_array.RebaseBurstStartMillis(start_millis);
    bursts_array.SortWithinBursts();
    bursts_array.SerialPrint();
  }

  Serial.println("== Hardware metrics end ==");
}

void TypingLatencyTester::Setup() {
  HardwareReport(sensor_pin_);
  pattern_list_.setup();
}

void TypingLatencyTester::button_main_pressed() {
  // Log.noticeln("-- Button main pressed start --");

  // Debug ms and sensor
  // sensorValue = analogRead(kSensorPin);
  // Serial.print(millis());
  // Serial.print("  ");
  // Serial.println(sensorValue);

  // if (cnt == 0) {
  //   pat.PreClear();
  // }
  // if (cnt == 1) {
  //   pat.Write();
  // }
  // if (cnt == 2) {
  //   pat.Clear();
  // }
  // ++cnt;
  // cnt %= 3;

  if (true) {
    auto pattern = pattern_list_.Current();
    if (pattern) {
      Sampler sampler = Sampler(*pattern, sensor_pin_);
      if (sampler.Run()) {
        sampler.Process();
        sampler.Report();
      }
    }
  }
  // Log.noticeln("-- Button main pressed end --");
}

// Static instance of Logger connected to the serial device
// Logger Log(Serial);
}  // namespace typing_latency_tester
