// Sample with brightness and time, SampleBurst, SampleBurstArray
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UTIL_SAMPLE_H_
#define TYPING_LATENCY_SRC_UTIL_SAMPLE_H_

#include <array>

#include "../system/board.h"
#include "../system/chrono.h"
#include "util.h"

namespace typing_latency_tester {

/// Returns MinMax of a fixed set of samples as a baseline or check.
MinMax SampleLight(int sensor_pin);

// === Sample ===

/// Brightness and millisecond time of a sample
struct Sample {
  int bright;
  impl::Milliseconds time;

  explicit Sample(int bright = 0, impl::Milliseconds time = 0_ms)
      : bright(bright), time(time) {}
};

/// Get one sample from sensor, with its time stamp
Sample GetSampleMillis(int sensor_pin);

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
    board.print("SampleBurst: ");
    board.print(start_millis.count());
    board.print(" ");
    board.print(start_micros.count());
    board.print(" ");
    board.print(end_micros.count());
    board.println();
    board.print("bright: ");
    for (const auto& s : samples) {
      board.print(s.bright);
      board.print(" ");
    }
    board.println();
    board.print("time  : ");
    for (const auto& s : samples) {
      board.print(s.time.count());
      board.print(" ");
    }
    board.println();
  }

  impl::Milliseconds start_millis;
  impl::Microseconds start_micros;
  std::array<Sample, N> samples;
  impl::Microseconds end_micros;
  bool sorted = false;
};

// === SampleBurstArray ===

/// Get array of CNT SampleBurst<N>. SampleBurst starts are separated by 1 ms.
template <std::size_t N, std::size_t CNT>
std::array<SampleBurst<N>, CNT> GetSampleBursts(
    int sensor_pin,     /// pin with sensor
    int micro_delay) {  /// delays within a SampleBurst
  const auto start_millis = impl::Milliseconds(board.millis());
  const auto next_micros_2k = impl::Microseconds(
      (board.micros() % 1000) + 2000);  // to start next burst with 1 ms spacing
  std::array<SampleBurst<N>, CNT> bursts;
  for (auto i = 0; i < CNT; ++i) {
    bursts[i].start_millis = impl::Milliseconds(board.millis());
    bursts[i].start_micros = impl::Microseconds(board.micros());
    // Get samples for burst
    for (auto j = 0; j < N; ++j) {
      bursts[i].samples[j] = GetSampleMillis(sensor_pin);
      board.delayMicroseconds(micro_delay);
    }
    bursts[i].end_micros = impl::Microseconds(board.micros());
    // Delay until time to start the next burst
    board.delayMicroseconds((next_micros_2k.count() - (board.micros() % 1000)) %
                            1000);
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

  void RebaseBurstStartMillis(impl::Milliseconds base) {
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
    impl::PrintLine(
        bursts_, [](SampleBurst<N>& b) { return b.Median(); }, "median ");
    impl::PrintLine(
        bursts_, [](const SampleBurst<N>& b) { return b.start_millis.count(); },
        "time_ms");
    impl::PrintLine(
        bursts_, [](const SampleBurst<N>& b) { return b.samples[0].bright; },
        "min    ");
    impl::PrintLine(
        bursts_,
        [](const SampleBurst<N>& b) { return b.samples[N - 1].bright; },
        "max    ");
  }

  /// Burst data
  std::array<SampleBurst<N>, CNT> bursts_;
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_UTIL_SAMPLE_H_
