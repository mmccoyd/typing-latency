// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sampler.h"

#include <Adafruit_USBD_CDC.h>
#include <ArduinoLog.h>

#include "baseline.h"
#include "config.h"
#include "util/delay.h"
#include "util/message.h"
#include "util/sample_array.h"

namespace typing_latency_tester {

// === Sampler ===

namespace {
/// Minimum brightness separation needed between A and B
constexpr int kSeparationNeeded = 3;

}  // namespace

our::expected<void, bool> Sampler::Run(Print& cdc) {
  Log.traceln("--- Run start ---");

  // Tell host, over serial USB, that we are starting
  SendPreStartMsg(board_, cdc);

  // Create baseline brightness ranges for A and B parts of pattern.
  baseline_ = Baseline(board_, cdc, pattern_);

  // If not enough brightness separation, tell user, return failure.
  if (baseline_.separation_ < kSeparationNeeded) {
    board_.Type("Not enough brightness separation between A and B: ");
    baseline_.TypeShort(board_);
    board_.Type("\n");
    return our::make_unexpected(false);
  }

  // Setup for AB
  const auto& pattern = pattern_;
  pattern.AFromSensor();
  pattern.BFromA();
  pattern.AFromB();
  board_.delay(impl::Milliseconds(400));

  // Sample the AB transitions
  const auto target_padding = baseline_.separation_ / 3;

  // Helper to sync within monitor refresh interval
  auto sync_delay = SyncDelay(board_, kMonitorRefreshHz, kABTransitionsToTime);

  int32_t zero_press_us = 0;
  const uint32_t monitor_refresh_interval_us = 1000000 / kMonitorRefreshHz;
  for (auto cycle = 0u; cycle < kABTransitionsToTime; ++cycle) {
    Log.traceln("AB cycle start %u ===", cycle);

    // Delay until desired monitor refresh sub interval
    sync_delay.DelayUntil(cycle);

    // Send A to B keys
    auto start_us = board_.micros();
    HidTimes hid_times = pattern.BFromA();
    // Fillin delta of press from first transition press modulo refresh interval
    if (cycle == 0) {
      zero_press_us = hid_times.press_us.count();
      hid_times.press_delta_mod_refresh_us = impl::Microseconds(0);
    } else {
      hid_times.press_delta_mod_refresh_us =
          impl::Microseconds((hid_times.press_us.count() - zero_press_us) %
                             monitor_refresh_interval_us);
    }

    // Collect brightness, stopping if transition completion detected
    auto samp_array =
        (baseline_.direction_ == Direction::kIncrease)
            ? SampleArrayLarge(board_, start_us,
                               baseline_.min_max_b.min - target_padding,
                               Direction::kIncrease)
            : SampleArrayLarge(board_, start_us,
                               baseline_.min_max_b.max + target_padding,
                               Direction::kDecrease);

    // Send log of Sample vs time to host
    SendAbMsg(board_, cdc, cycle, hid_times, samp_array);  // Takes about 10 ms
    // Allow message to finish and give TinyUSB a chance to catch up
    // Running just TinyUSBDevice.task() is not enought.
    cdc.flush();
    board_.delay(impl::Milliseconds(1));

    // Store latency in latencies array
    latencies_[cycle] = samp_array.latency_;

    // Reset with a BA transition
    pattern.AFromB();
    board_.delay(impl::Milliseconds(400));
  }

  // Return to center
  pattern.SensorFromA();
  board_.delay(impl::Milliseconds(400));

  return {};
}

}  // namespace typing_latency_tester
