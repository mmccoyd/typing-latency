// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "hardware_metrics.h"

#include <Arduino.h>

#include <array>
#include <chrono>

#include "chrono.h"
#include "free_memory.h"
#include "sample.h"

namespace typing_latency_tester {
namespace impl {

const auto kMetricsBurstsInArray = 30;
const auto kMetricsSamplesPerBurst = 7;
const auto kMetricsSampleDelayMicros = 50;

void RunHardwareMetrics(int sensor_pin) {
  Serial.println("== Hardware metrics begin ==");

  Serial.print("Free memory: ");
  Serial.println(impl::freeMemory());

  Serial.println("Clock access:");

  // Milliseconds now
  Serial.print("Millis: ");
  Serial.println(millis());

  // Microsecond calls
  {
    const auto kMicroSampleCount = 10;
    std::array<impl::Microseconds, kMicroSampleCount> micro_samples;
    // Query the time and store
    auto micros_pre = impl::Microseconds(micros());
    for (auto i = 0; i < kMicroSampleCount; ++i) {
      micro_samples[i] = Microseconds(micros());
    }
    auto micros_post = impl::Microseconds(micros());
    // Total time
    auto total_time = micros_post - micros_pre;
    Serial.print("Takes ");
    Serial.print(total_time.count() / kMicroSampleCount);
    Serial.print(" μs to call micros() and store as Microseconds in an array.");
    Serial.print(" Based on ");
    Serial.print(kMicroSampleCount);
    Serial.println(" repeats.");
  }

  // Print line time
  {
    auto kRepeatCount = 3;
    auto micros_pre = impl::Microseconds(micros());
    for (auto i = 0; i < kRepeatCount; ++i) {
      Serial.print("Micros: ");
      Serial.println(micros());
    }
    auto micros_post = impl::Microseconds(micros());
    Serial.print("Takes ");
    Serial.print((micros_post - micros_pre).count() / kRepeatCount);
    Serial.print(
        " μs to print each line with a call to micros() above. Based on ");
    Serial.print(kRepeatCount);
    Serial.println(" repeats.");
  }

  // Sensor raw data
  {
    Serial.println("Sensor access:");
    const auto kSampleCount = 100;
    std::array<Sample, kSampleCount> samples;
    auto micros_pre = impl::Microseconds(micros());
    // Query the sensor and store
    for (auto i = 0; i < kSampleCount; ++i) {
      samples[i] = GetSampleMillis(sensor_pin);
    }
    auto micros_post = impl::Microseconds(micros());
    // Total time
    auto total_time = micros_post - micros_pre;
    Serial.print("Takes ");
    Serial.print(total_time.count() / 100);
    Serial.print(" μs for a sensor reading and store into array. Based on ");
    Serial.print(kSampleCount);
    Serial.println(" repeats.");

    // Readings
    Serial.print("Sensor readings: ");
    for (auto i = 0; i < kSampleCount; ++i) {
      Serial.print(samples[i].bright);
      Serial.print(" ");
    }
    Serial.println();
  }

  {  // Sample bursts
    Serial.println("Sensor Bursts timed 1 ms apart.");
    auto start_millis = impl::Milliseconds(millis());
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
