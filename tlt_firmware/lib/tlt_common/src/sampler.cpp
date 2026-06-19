// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sampler.h"

#include <ArduinoLog.h>

#include "baseline.h"
#include "config.h"
#include "report/message.h"
#include "util/refresh_delay.h"
#include "util/sample_array.h"

namespace typing_latency_tester {

// === Sampler ===

namespace {
/// Minimum brightness separation needed between A and B
constexpr Brightness kSeparationNeeded{3};
}  // namespace

HidTimes Sampler::TypeTimed(const KeySeq& keys) {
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
    board_.Type("Not enough AB brightness separation: ");
    baseline_.TypeShort(board_);
    board_.Type("\n");
    return tl::unexpected(false);
  }

  // Setup for AB
  const auto& pattern = pattern_;
  board_.Type(pattern.a_from_sensor);
  board_.Type(pattern.b_from_a);
  board_.Type(pattern.a_from_b);
  board_.delay(impl::Milliseconds(400));

  // Sample the AB transitions

  const Brightness target_padding{baseline_.separation_ * 0.3333333f};

  /// Cache logging level
  auto log_level = Log.getLevel();

  // Helper to sync within monitor refresh interval
  auto refresh_delay =
      RefreshDelay(board_, refresh_hz_, kPasses, kSubIntervals);

  // Decorrelate the press schedule from the recent USB ack
  // that the run's timing is otherwise anchored to,
  // so the acknowledgment pattern is not identical run to run.
  board_.DelayRandomMicros(impl::Microseconds(kPreStartJitterMaxUs));

  refresh_delay.SetStart();
  auto id = 0u;
  for (auto pass = 0u; pass < kPasses; ++pass) {
    for (auto sub = 0u; sub < kSubIntervals; ++sub) {
      if (log_level >= LOG_LEVEL_TRACE) {
        Log.traceln("\r\n === Starting AB for sub %u pass %u ===", sub, pass);
      }

      // Delay until desired monitor refresh sub interval
      std::ignore =
          refresh_delay.DelayUntil(pass, sub);  // ignore the target offset

      // Send A to B keys
      auto type_pre_us = board_.micros();
      HidTimes hid_times = TypeTimed(pattern.b_from_a);

      // Fill in offset of press within the refresh interval
      hid_times.press_delta_mod_refresh_us =
          refresh_delay.OffsetOf(hid_times.press_us);

      // Collect brightness, stopping if transition completion detected
      auto samp_array =
          (baseline_.direction_ == Direction::kIncrease)
              ? SampleArrayLarge(board_, type_pre_us,
                                 baseline_.min_max_b.min - target_padding,
                                 Direction::kIncrease)
              : SampleArrayLarge(board_, type_pre_us,
                                 baseline_.min_max_b.max + target_padding,
                                 Direction::kDecrease);

      // Log loop inner lag
      if (log_level >= LOG_LEVEL_TRACE) {
        Log.traceln("HID press delta from refresh start:     %u",
                    hid_times.press_us - refresh_delay.GetStartTime());
      }

      // Send log of Sample vs time to host
      SendAbMsg(board_, cdc, id, sub, pass, hid_times,
                samp_array);  // Takes about 10 ms

      // Store latency in latencies array
      latencies_[id++] = samp_array.latency_;

      // Reset with a BA transition
      board_.Type(pattern.a_from_b);
      board_.delay(impl::Milliseconds(400));
    }
  }

  // Return to center
  board_.Type(pattern.sensor_from_a);
  board_.delay(impl::Milliseconds(400));

  return {};
}

}  // namespace typing_latency_tester
