// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "hardware_metrics.h"

#include <array>

#include "../util/sample_array.h"
#include "board/board.h"
#include "chrono.h"
#include "config.h"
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
  out.println(R"(    "type": "hardware metrics",)");

  out.printf(R"(    "board_name": "%s")", kBoardName);
  out.println(",");

  FreeMemoryPrint(out);
  out.println(",");

  // Milliseconds now
  out.print(R"(    "Clock now, ms": )");
  out.print(board.millis().count());
  out.println(",");

  // Microsecond calls
  {
    // Array to store several timer samples in
    const auto kMicroSampleCount = 101u;
    std::array<impl::Microseconds, kMicroSampleCount> micro_samples;
    // Get the time and store
    for (auto& sample : micro_samples) {
      sample = board.micros();
    }
    // Total time
    auto total_micros = (micro_samples.back() - micro_samples.front()).count();
    // Average micros per call
    out.printf(R"(    "Microseconds call and store, μs": %.2f,)",
               total_micros / (static_cast<double>(kMicroSampleCount) - 1.0));
    out.println();
    // First, last, and diff micros
    out.printf(R"(    "Based on micros() x %u": [%u, %u, %u],)",
               kMicroSampleCount, micro_samples.front().count(),
               micro_samples.back().count(), total_micros);
    out.println();
  }

  // Print static line time
  {
    const auto kRepeatCount = 3;
    // NOLINTNEXTLINE(modernize-avoid-c-arrays,cppcoreguidelines-avoid-c-arrays)
    const char* lines[kRepeatCount] = {R"(    "skip static 1": 1,)",
                                       R"(    "skip static 2": 2,)",
                                       R"(    "skip static 3": 3,)"};
    auto start_micros = board.micros();
    for (auto& line : lines) {
      out.println(line);
    }
    auto end_micros = board.micros();
    out.printf(R"(    "Static print line, μs": %u,)",
               (end_micros - start_micros).count() / kRepeatCount);
    out.println();
  }

  // Print line time
  {
    const auto kRepeatCount = 3;
    // NOLINTNEXTLINE(modernize-avoid-c-arrays,cppcoreguidelines-avoid-c-arrays)
    const char* headers[kRepeatCount] = {"    \"skip dynamic 1\": %d,\r\n",
                                         "    \"skip dynamic 2\": %d,\r\n",
                                         "    \"skip dynamic 3\": %d,\r\n"};
    auto start_micros = board.micros();
    for (auto& header : headers) {
      out.printf(header, board.micros().count());
    }
    auto end_micros = board.micros();
    auto average = (end_micros - start_micros).count() / kRepeatCount;
    out.printf("    \"Dynamic print line, μs\": %d,\r\n", average);
  }

  // Sensor raw data
  {
    constexpr auto kReadingCount = 100;
    std::array<Reading, kReadingCount> readings;
    auto start_micros = board.micros();
    // Query the sensor and store
    std::generate(readings.begin(), readings.end(),
                  [&sensor]() { return Reading::Create(sensor); });
    auto end_micros = board.micros();
    // Total time
    auto total_time = end_micros - start_micros;
    const auto average = total_time.count() / kReadingCount;
    out.printf("    \"Sensor read and store, μs\": %u,\r\n", average);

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
    bursts_array.Print(out, false);
  }

  out.println("}");
}

}  // namespace impl
}  // namespace typing_latency_tester
