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

void RunHardwareMetrics(const Sensor& sensor, Print& out) {
  // With all Serial prints not breaking a JSON parser
  out.println("{");
  out.println(R"(    "type": "Hardware metrics",)");

  FreeMemoryPrint();
  out.println(",");

  // Milliseconds now
  out.print(R"(    "Millis now": )");
  out.print(board.millis().count());
  out.println(",");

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
    out.print(R"(    "Microseconds call timing": ")");
    out.print("Call micros() and store: Takes ");
    out.print(total_time.count() / kMicroSampleCount);
    out.print(" μs to call and store as Microseconds in an array.");
    out.print(" Total time ");
    out.print(total_time.count());
    out.print(" μs, for ");
    out.print(kMicroSampleCount);
    out.println(" repeats.\",");
  }

  // Print line time
  {
    const auto kRepeatCount = 3;
    // NOLINTNEXTLINE(modernize-avoid-c-arrays,cppcoreguidelines-avoid-c-arrays)
    const char* headers[kRepeatCount] = {
        R"(    "Micros1": )", R"(    "Micros2": )", R"(    "Micros3": )"};
    auto micros_pre = board.micros();
    for (auto& header : headers) {
      out.print(header);
      out.print(board.micros().count());
      out.println(",");
    }
    auto micros_post = board.micros();
    out.print(R"(    "Print line call timing": "Takes )");
    out.print((micros_post - micros_pre).count() / kRepeatCount);
    out.print(
        " μs to print each line with a call to micros() above. Based on ");
    out.print(kRepeatCount);
    out.println(" repeats.\",");
  }

  // Sensor raw data
  {
    out.print(R"(    "Sensor access": ")");
    constexpr auto kReadingCount = 100;
    std::array<Reading, kReadingCount> readings;
    auto micros_pre = board.micros();
    // Query the sensor and store
    std::generate(readings.begin(), readings.end(),
                  [&sensor]() { return Reading::Create(sensor); });
    auto micros_post = board.micros();
    // Total time
    auto total_time = micros_post - micros_pre;
    out.print("Sensor read: Takes ");
    out.print(total_time.count() / 100);
    out.print(" μs to read a sensor and store in an array. Based on ");
    out.print(kReadingCount);
    out.println(" repeats.\",");

    // Readings
    out.print(R"(    "Sensor readings": ")");
    for (const auto& read : readings) {
      out.print(read.bright);
      out.print(" ");
    }
    out.println("\",");
  }

  {  // Sample bursts
    out.println(R"(    "Sensor Bursts": "timed 1 ms apart.",)");
    auto start_micros = board.micros();
    auto samples_to_take = 15u;
    auto bursts_array = SampleArraySmall(
        sensor, start_micros, [&samples_to_take](int /*brightness*/) {
          --samples_to_take;
          return samples_to_take == 0;
        });
    bursts_array.Print(out);
    out.println();
  }

  out.println("}");
}

}  // namespace impl
}  // namespace typing_latency_tester
