// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sampler.h"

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
constexpr Brightness kSeparationNeeded{3};
}  // namespace

HidTimes Sampler::TypeTimed(const Keys& keys) {
  // Save timestamps for the first key, type them all
  bool is_first = true;
  HidTimes ret_val;

  // Type each key
  for (auto k : keys) {
    HidTimes times = board_.Type(k);
    if (is_first) {
      ret_val = times;
      is_first = false;
    }
  }
  return ret_val;
}

tl::expected<void, bool> Sampler::Run(TltPrint& cdc) {
  Log.traceln("--- Run start ---");

  // Tell host, over serial USB, that we are starting
  SendPreStartMsg(board_, cdc);

  // Create baseline brightness ranges for A and B parts of pattern.
  baseline_ = Baseline(board_, cdc, refresh_hz_, pattern_);

  // If not enough brightness separation, tell user, return failure.
  if (baseline_.separation_ < kSeparationNeeded) {
    board_.Type("Not enough brightness separation between A and B: ");
    baseline_.TypeShort(board_);
    board_.Type("\n");
    return tl::unexpected(false);
  }

  // Setup for AB
  const auto& pattern = pattern_;
  board_.Type(pattern.GetAFromSensor());
  board_.Type(pattern.GetBFromA());
  board_.Type(pattern.GetAFromB());
  board_.delay(impl::Milliseconds(400));

  // Sample the AB transitions

  const Brightness target_padding{baseline_.separation_ * 0.3333333f};

  // Helper to sync within monitor refresh interval
  auto sync_delay = SyncDelay(board_, refresh_hz_, kABTransitionsToTime);

  int32_t zero_press_us = 0;
  const uint32_t monitor_refresh_interval_us = 1'000'000 / refresh_hz_;
  for (auto cycle = 0u; cycle < kABTransitionsToTime; ++cycle) {
    Log.traceln("AB cycle start %u ===", cycle);

    // Delay until desired monitor refresh sub interval
    sync_delay.DelayUntil(cycle);

    // Send A to B keys
    auto start_us = board_.micros();
    HidTimes hid_times = TypeTimed(pattern.GetBFromA());
    // Fillin delta of press from first transition-press modulo refresh-interval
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

    // Store latency in latencies array
    latencies_[cycle] = samp_array.latency_;

    // Reset with a BA transition
    board_.Type(pattern.GetAFromB());
    board_.delay(impl::Milliseconds(400));
  }

  // Return to center
  board_.Type(pattern.GetSensorFromA());
  board_.delay(impl::Milliseconds(400));

  return {};
}

}  // namespace typing_latency_tester
