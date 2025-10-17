// Sample with brightness and time, SampleBurst, SampleBurstArray
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UTIL_SAMPLE_H_
#define TYPING_LATENCY_SRC_UTIL_SAMPLE_H_

#include <Arduino.h>

#include <algorithm>
#include <array>

#include "util.h"

namespace typing_latency_tester {

/// Returns MinMax of a fixed set of samples as a baseline or check.
MinMax SampleLight(int sensor_pin);

// === Sample ===

/// Brightness and time of a sample
struct Sample {
  int bright;
  uint32_t time;

  explicit Sample(int bright = 0, int time = 0) : bright(bright), time(time) {}
};

/// Get one sample from sensor, with its time stamp
Sample GetSampleMicros(int sensor_pin);

// === SampleBurst ===

/// N Samples close in time
template <std::size_t N>
class SampleBurst {
 public:
  /// Returns median brightness
  int Median() {
    if (!sorted) {
      Sort();
    }
    return samples[N / 2].bright;
  }
  /// Sort by brightness increasing
  void Sort() {
    std::sort(
        samples.begin(), samples.end(),
        [](const Sample& a, const Sample& b) { return a.bright < b.bright; });
    sorted = true;
  }
  /// Print to Serial
  void SerialPrint() {
    Serial.print("SampleBurst: ");
    Serial.print(start_millis);
    Serial.print(" ");
    Serial.print(start_micros);
    Serial.print(" ");
    Serial.print(end_micros);
    Serial.println();
    Serial.print("bright: ");
    for (const auto& s : samples) {
      Serial.print(s.bright);
      Serial.print(" ");
    }
    Serial.println();
    Serial.print("time  : ");
    for (const auto& s : samples) {
      Serial.print(s.time);
      Serial.print(" ");
    }
    Serial.println();
  }

  uint32_t start_millis;
  uint32_t start_micros;
  std::array<Sample, N> samples;
  uint32_t end_micros;
  bool sorted = false;
};

// === SampleBurstArray ===

/// Get array of CNT SampleBurst<N>. SampleBurst starts are separated by 1 ms.
template <std::size_t N, std::size_t CNT>
std::array<SampleBurst<N>, CNT> GetSampleBursts(
    int sensor_pin,     /// pin with sensor
    int micro_delay) {  /// delays within a SampleBurst
  const auto start_millis = millis();
  const auto next_micros_2k =
      (micros() % 1000) + 2000;  // to start next burst with 1 ms spacing
  std::array<SampleBurst<N>, CNT> bursts;
  for (auto i = 0; i < CNT; ++i) {
    bursts[i].start_millis = millis();
    bursts[i].start_micros = micros();
    // Get samples for burst
    for (auto j = 0; j < N; ++j) {
      bursts[i].samples[j] = GetSampleMicros(sensor_pin);
      delayMicroseconds(micro_delay);
    }
    bursts[i].end_micros = micros();
    // Delay until time to start the next burst
    delayMicroseconds((next_micros_2k - (micros() % 1000)) % 1000);
  }
  return bursts;
}

/// Array of SampleBursts taken together over time
template <std::size_t N, std::size_t CNT>
class SampleBurstArray {
 public:
  /// Create by sampling sensor
  SampleBurstArray(int sensor_pin, int micro_delay)
      : bursts_(GetSampleBursts<N, CNT>(sensor_pin, micro_delay)) {}

  void RebaseBurstStartMillis(int base) {
    for (auto& burst : bursts_) {
      burst.start_millis -= base;
    }
  }
  void SortWithinBursts() {
    for (auto& burst : bursts_) {
      burst.Sort();
    }
  }
  /// Print median, ms times, min, max on separate lines
  void SerialPrint() {
    our::PrintLine(
        bursts_, [](SampleBurst<N>& b) { return b.Median(); }, "median ");
    our::PrintLine(
        bursts_, [](const SampleBurst<N>& b) { return b.start_millis; },
        "time_ms");
    our::PrintLine(
        bursts_, [](const SampleBurst<N>& b) { return b.samples[0].bright; },
        "min    ");
    our::PrintLine(
        bursts_,
        [](const SampleBurst<N>& b) { return b.samples[N - 1].bright; },
        "max    ");
  }

  /// Burst data
  std::array<SampleBurst<N>, CNT> bursts_;
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_UTIL_SAMPLE_H_
