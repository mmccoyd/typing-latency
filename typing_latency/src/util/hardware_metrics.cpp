// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "hardware_metrics.h"

#include <Arduino.h>

#include <array>

#include "sample.h"

namespace typing_latency_tester {
namespace impl {

const auto kMetricsBurstsInArray = 30;
const auto kMetricsSamplesPerBurst = 7;
const auto kMetricsSampleDelayMicros = 50;

void RunHardwareMetrics(int sensor_pin) {
  Serial.println("== Hardware metrics begin ==");

  // Milliseconds now
  Serial.print("Millis: ");
  Serial.println(millis());

  Serial.println("Clock access:");
  // Print line time
  for (auto i = 0; i < 2; ++i) {
    auto micros_pre = micros();
    Serial.print("Micros: ");
    Serial.println(micros());
    auto micros_post = micros();
    Serial.print("Time to get micros and print above line (μs): ");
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
    Serial.print(" micros() readings into array: ");
    Serial.print(micros_post - micros_pre);
    Serial.println(" μs");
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
    Serial.println("Sensor access:");
    const auto kSampleCount = 100;
    std::array<Sample, kSampleCount> samples;
    auto micros_pre = micros();
    // Query the sensor and store
    for (auto i = 0; i < kSampleCount; ++i) {
      samples[i] = GetSampleMicros(sensor_pin);
    }
    auto micros_post = micros();
    // Total time
    Serial.print("Time for ");
    Serial.print(kSampleCount);
    Serial.print(" sensor readings into array: ");
    Serial.print(micros_post - micros_pre);
    Serial.println(" μs");
    // Gap times
    Serial.print("Time to read sensor into array (μs): ");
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
    Serial.println("Sensor Bursts:");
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

}  // namespace impl
}  // namespace typing_latency_tester
