// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "hardware_metrics.h"

#include <array>

#include "../board/board.h"
#include "../util/sample_array.h"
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
  static Reading Create() { return {board.analogRead(), board.millis()}; }
  int bright{0};
  impl::Microseconds time{0};

 private:
  Reading(int brightness, impl::Microseconds time)
      : bright(brightness), time(time) {}
};
}  // namespace

void RunHardwareMetrics() {
  board.println("== Hardware metrics begin ==");

  FreeMemorySerialPrint();

  board.println("Clock access:");

  // Milliseconds now
  board.print("Millis: ");
  board.println(board.millis().count());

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
    auto micros_pre = board.micros();
    for (auto i = 0; i < kRepeatCount; ++i) {
      board.print("Micros: ");
      board.println(board.micros().count());
    }
    auto micros_post = board.micros();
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
    constexpr auto kReadingCount = 100;
    std::array<Reading, kReadingCount> readings;
    auto micros_pre = board.micros();
    // Query the sensor and store
    std::generate(readings.begin(), readings.end(),
                  []() { return Reading::Create(); });
    auto micros_post = board.micros();
    // Total time
    auto total_time = micros_post - micros_pre;
    board.print("Takes ");
    board.print(total_time.count() / 100);
    board.print(" μs to read a sensor and store in an array. Based on ");
    board.print(kReadingCount);
    board.println(" repeats.");

    // Readings
    board.print("Sensor readings: ");
    for (const auto& read : readings) {
      board.print(read.bright);
      board.print(" ");
    }
    board.println();
  }

  {  // Sample bursts
    board.println("Sensor Bursts timed 1 ms apart.");
    auto start_micros = board.micros();
    auto samples_to_take = 15u;
    auto bursts_array =
        SampleArray(start_micros, [&samples_to_take](int /*brightness*/) {
          --samples_to_take;
          return samples_to_take == 0;
        });
    bursts_array.Print();
  }

  {  // Time to send to Keyboard HID
     // Just a rough timing test.
     // It doesn't work to avoid syncing with the USB polling.
    board.println("Keyboard HID rough timing tests");

    board.type_metrics_report();
    board.type_metrics_report();
    board.type_metrics_report();

    // board.delay(impl::Milliseconds(5));
    // auto start = board.micros();
    // board.pressEsc();
    // board.print("  Pressing one key: ");
    // board.print(board.micros().count() - start.count());
    // board.println(" us.");
    //
    // board.delay(impl::Milliseconds(5));
    // start = board.micros();
    // board.releaseEsc();
    // board.print("  Releasing one key: ");
    // board.print(board.micros().count() - start.count());
    // board.println(" us.");
    //
    // board.delay(impl::Milliseconds(5));
    // start = board.micros();
    // board.pressEsc();
    // board.releaseEsc();
    // board.print("  Pressing and releasing one key: ");
    // board.print(board.micros().count() - start.count());
    // board.println(" us.");
    //
    // board.delay(impl::Milliseconds(5));
    // start = board.micros();
    // board.writeEsc();
    // board.print("  Writing one key: ");
    // board.print(board.micros().count() - start.count());
    // board.println(" us.");
    //
    // board.delay(impl::Milliseconds(5));
    // start = board.micros();
    // board.printEsc();
    // board.print("  Printing one key: ");
    // board.print(board.micros().count() - start.count());
    // board.println(" us.");
  }

  board.println("== Hardware metrics end ==");
}

}  // namespace impl
}  // namespace typing_latency_tester
