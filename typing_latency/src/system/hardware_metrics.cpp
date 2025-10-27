// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "hardware_metrics.h"

#include <array>

#include "../board/board.h"
#include "../util/sample.h"
#include "chrono.h"
#include "free_memory.h"

namespace typing_latency_tester {
namespace impl {

const auto kMetricsBurstsInArray = 30;
const auto kMetricsSamplesPerBurst = 7;
const auto kMetricsSampleDelayMicros = 50;

void RunHardwareMetrics(int sensor_pin) {
  board.println("== Hardware metrics begin ==");

  board.print("Free memory: ");
  board.println(impl::FreeMemory());

  board.println("Clock access:");

  // Milliseconds now
  board.print("Millis: ");
  board.println(board.millis());

  // Microsecond calls
  {
    const auto kMicroSampleCount = 100;
    std::array<impl::Microseconds, kMicroSampleCount> micro_samples;
    // Query the time and store
    auto micros_pre = impl::Microseconds(board.micros());
    for (auto i = 0; i < kMicroSampleCount; ++i) {
      micro_samples[i] = Microseconds(board.micros());
    }
    auto micros_post = impl::Microseconds(board.micros());
    (void)micro_samples;
    // Total time
    auto total_time = micros_post - micros_pre;
    board.print("Takes ");
    board.print(total_time.count() / kMicroSampleCount);
    board.print(" μs to call micros() and store as Microseconds in an array.");
    board.print(" Total time ");
    board.print(total_time.count());
    board.print(" μs, for ");
    board.print(kMicroSampleCount);
    board.println(" repeats.");
  }

  // Print line time
  {
    auto kRepeatCount = 3;
    auto micros_pre = impl::Microseconds(board.micros());
    for (auto i = 0; i < kRepeatCount; ++i) {
      board.print("Micros: ");
      board.println(board.micros());
    }
    auto micros_post = impl::Microseconds(board.micros());
    board.print("Takes ");
    board.print((micros_post - micros_pre).count() / kRepeatCount);
    board.print(
        " μs to print each line with a call to micros() above. Based on ");
    board.print(kRepeatCount);
    board.println(" repeats.");
  }

  // Sensor raw data
  {
    board.println("Sensor access:");
    const auto kSampleCount = 100;
    std::array<Sample, kSampleCount> samples;
    auto micros_pre = impl::Microseconds(board.micros());
    // Query the sensor and store
    for (auto i = 0; i < kSampleCount; ++i) {
      samples[i] = GetSampleMillis(sensor_pin);
    }
    auto micros_post = impl::Microseconds(board.micros());
    // Total time
    auto total_time = micros_post - micros_pre;
    board.print("Takes ");
    board.print(total_time.count() / 100);
    board.print(" μs for a sensor reading and store into array. Based on ");
    board.print(kSampleCount);
    board.println(" repeats.");

    // Readings
    board.print("Sensor readings: ");
    for (auto i = 0; i < kSampleCount; ++i) {
      board.print(samples[i].bright);
      board.print(" ");
    }
    board.println();
  }

  {  // Sample bursts
    board.println("Sensor Bursts timed 1 ms apart.");
    auto start_millis = impl::Milliseconds(board.millis());
    auto bursts_array =
        SampleBurstArray<kMetricsSamplesPerBurst, kMetricsBurstsInArray>(
            sensor_pin, kMetricsSampleDelayMicros);
    bursts_array.RebaseBurstStartMillis(start_millis);
    bursts_array.SortWithinBursts();
    bursts_array.SerialPrint();
  }

  board.println("== Hardware metrics end ==");
}

}  // namespace impl
}  // namespace typing_latency_tester
