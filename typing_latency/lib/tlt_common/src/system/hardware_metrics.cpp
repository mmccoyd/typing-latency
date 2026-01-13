// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "hardware_metrics.h"

#include <array>

#include "../util/sample_array.h"
#include "board/board.h"
#include "chrono.h"
#include "free_memory.h"

namespace typing_latency_tester {
namespace impl {

const auto kMetricsBurstsInArray = 30;
const auto kMetricsSamplesPerBurst = 7;
const auto kMetricsSampleDelayMicros = Microseconds(50);

namespace {
/// Brightness and microsecond time of a sensor reading, just for benchmarking
struct Reading {
  Reading() = default;
  static Reading Create(const Sensor& sensor) {
    return {sensor.Read(), board.millis()};
  }
  uint32_t bright{0};
  impl::Microseconds time{0};

 private:
  Reading(uint32_t brightness, impl::Microseconds time)
      : bright(brightness), time(time) {}
};
}  // namespace

void RunHardwareMetrics(const Sensor& sensor) {
  // With all Serial prints not breaking a JSON parser
  board.println("{");
  board.println(R"(    "type": "Hardware metrics",)");

  FreeMemorySerialPrint();
  board.println(",");

  // Milliseconds now
  board.print(R"(    "Millis now": )");
  board.print(board.millis().count());
  board.println(",");


  // Microsecond calls
  {
    const auto kMicroSampleCount = 100;
    std::array<impl::Microseconds, kMicroSampleCount> micro_samples;
    // Query the time and store
    auto micros_pre = board.micros();
    for (auto i = 0; i < kMicroSampleCount; ++i) {
      micro_samples[i] = board.micros();
    }
    auto micros_post = board.micros();
    (void)micro_samples;
    // Total time
    auto total_time = micros_post - micros_pre;
    board.print(R"(    "Microseconds call timing": ")");
    board.print("Call micros() and store: Takes ");
    board.print(total_time.count() / kMicroSampleCount);
    board.print(" μs to call and store as Microseconds in an array.");
    board.print(" Total time ");
    board.print(total_time.count());
    board.print(" μs, for ");
    board.print(kMicroSampleCount);
    board.println(" repeats.\",");
  }

  // Print line time
  {
    const auto kRepeatCount = 3;
    const char* keys[kRepeatCount] = {
      R"(    "Micros1": )",
      R"(    "Micros2": )",
      R"(    "Micros3": )"};
    auto micros_pre = board.micros();
    for (auto i = 0; i < kRepeatCount; ++i) {
      board.print(keys[i]);
      board.print(board.micros().count());
      board.println(",");
    }
    auto micros_post = board.micros();
    board.print(R"(    "Print line call timing": "Takes )");
    board.print((micros_post - micros_pre).count() / kRepeatCount);
    board.print(
        " μs to print each line with a call to micros() above. Based on ");
    board.print(kRepeatCount);
    board.println(" repeats.\",");
  }

  // Sensor raw data
  {
    board.print(R"(    "Sensor access": ")");
    constexpr auto kReadingCount = 100;
    std::array<Reading, kReadingCount> readings;
    auto micros_pre = board.micros();
    // Query the sensor and store
    std::generate(readings.begin(), readings.end(),
                  [&sensor]() { return Reading::Create(sensor); });
    auto micros_post = board.micros();
    // Total time
    auto total_time = micros_post - micros_pre;
    board.print("Sensor read: Takes ");
    board.print(total_time.count() / 100);
    board.print(" μs to read a sensor and store in an array. Based on ");
    board.print(kReadingCount);
    board.println(" repeats.\",");

    // Readings
    board.print(R"(    "Sensor readings": ")");
    for (const auto& read : readings) {
      board.print(read.bright);
      board.print(" ");
    }
    board.println("\",");
  }

  {  // Sample bursts
    board.println(R"(    "Sensor Bursts": "timed 1 ms apart.",)");
    auto start_micros = board.micros();
    auto samples_to_take = 15u;
    auto bursts_array = SampleArraySmall(
        sensor, start_micros, [&samples_to_take](int /*brightness*/) {
          --samples_to_take;
          return samples_to_take == 0;
        });
    bursts_array.Print();
    board.println();
  }

  board.println("}");
}

}  // namespace impl
}  // namespace typing_latency_tester
