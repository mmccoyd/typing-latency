// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "report/hardware.h"

#include <array>

#include "config.h"
#include "data_types.h"
#include "pal/board.h"
#include "system/free_memory.h"
#include "util/sample_array.h"

namespace typing_latency_tester::impl {

namespace {
/// Brightness and microsecond time of a sensor reading, just for benchmarking
struct Reading {
  Reading() = default;
  static Reading Create(const Board& board) {
    return {board.Read(), board.micros()};
  }
  Brightness bright{0};
  impl::Microseconds time{0};

 private:
  Reading(Brightness brightness, impl::Microseconds time)
      : bright(brightness), time(time) {}
};
}  // namespace

void RunHardwareMetrics(Board& board, TltPrint& out) {
  // With all Serial prints not breaking a JSON parser
  out.println("{");
  out.println(R"(    "type": "hardware metrics",)");

  out.print(R"(    "board_name": ")");
  out.print(kBoardName);
  out.println(R"(",)");

  FreeMemoryPrint(out);
  out.println(",");

  // Milliseconds now, at full width so it stays a true uptime for as
  // long as the board runs
  out.print(R"(    "Clock now, ms": )");
  out.printU64(board.millis().count());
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
    out.print(R"(    "Microseconds call and store avg over 100 times, ns": )");
    out.print(static_cast<uint32_t>(total_micros * 10));
    out.println(",");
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
    out.print(R"(    "Static print line, μs": )");
    out.print(static_cast<uint32_t>((end_micros - start_micros).count() /
                                    kRepeatCount));
    out.println(",");
  }

  // Print line time
  {
    const auto kRepeatCount = 3;
    // NOLINTNEXTLINE(modernize-avoid-c-arrays,cppcoreguidelines-avoid-c-arrays)
    const char* headers[kRepeatCount] = {
        "    \"skip dynamic 1\": ",
        "    \"skip dynamic 2\": ",
        "    \"skip dynamic 3\": ",
    };
    auto start_micros = board.micros();
    for (auto& header : headers) {
      out.print(header);
      // Filler value to make the line dynamic; narrowed to hold the
      // timing on the same integer print path as the static lines.
      out.print(static_cast<uint32_t>(board.micros().count()));
      out.println(",");
    }
    auto end_micros = board.micros();
    auto average = (end_micros - start_micros).count() / kRepeatCount;
    out.print("    \"Dynamic print line, μs\": ");
    out.print(static_cast<uint32_t>(average));
    out.println(",");
  }

  // Sensor raw data
  {
    constexpr auto kReadingCount = 100;
    std::array<Reading, kReadingCount> readings;
    auto start_micros = board.micros();
    // Query the sensor and store
    std::generate(readings.begin(), readings.end(),
                  [&board]() { return Reading::Create(board); });
    auto end_micros = board.micros();
    // Total time
    auto total_time = end_micros - start_micros;
    const auto average = total_time.count() / kReadingCount;
    out.print("    \"Sensor read and store, μs\": ");
    out.print(static_cast<uint32_t>(average));
    out.println(",");

    // Readings
    out.print(R"(    "Sensor readings": ")");
    for (const auto& read : readings) {
      out.print(read.bright.value());
      out.print(" ");
    }
    out.println("\",");
  }

  {  // Sample bursts
    out.println(R"(    "Sensor Bursts": "timed 1 ms apart.",)");
    auto start_micros = board.micros();
    auto samples_to_take = 15u;
    auto bursts_array =
        SampleArraySmall(board, start_micros, [&samples_to_take](Brightness) {
          --samples_to_take;
          return samples_to_take == 0;
        });
    bursts_array.Print(out, false);
  }
  out.println("}");
}

}  // namespace typing_latency_tester::impl
