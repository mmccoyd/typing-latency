// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sampler.h"

#include <ArduinoLog.h>

#include "baseline.h"
#include "config.h"
#include "report/message.h"
#include "util/ms_window.h"
#include "util/refresh_delay.h"
#include "util/refresh_lattice.h"
#include "util/sample_array.h"

namespace typing_latency_tester {

// === Sampler ===

namespace {
/// Minimum brightness separation needed between A and B
/// spans the sub-samples saw, in codes.
/// With 10-bit reads, it was 3, so with 12 bits, it's 12.
constexpr CleanedBright kSeparationNeeded = SubSampleFromCodes(Brightness{12});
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

void Sampler::SyncRefreshStart(RefreshLattice& lattice, CleanedBright b_goal) {
  // Find when the monitor refresh reaches us, with one sample transition.
  // Use that as the start of the refresh interval we will span.
  // Consistency runs around +- 1 ms, which makes this useful.

  // Send A to B keys, measure brightness, reset with B to A keys
  auto type_pre_us = board_.micros();
  [[maybe_unused]] HidTimes hid_times = TypeTimed(pattern_.b_from_a);
  auto sync_sample =
      SampleArrayLarge(board_, type_pre_us, b_goal, baseline_.direction_);
  board_.Type(pattern_.a_from_b);

  // Set the refresh start to the cross detected, otherwise to our start above
  lattice.SetStart(type_pre_us + ((sync_sample.has_cross_)
                                      ? sync_sample.cross_us_
                                      : impl::Milliseconds(0)));

  board_.delay(impl::Milliseconds(400));
}

tl::expected<void, bool> Sampler::Run(TltPrint& cdc) {
  Log.traceln("--- Run start ---");

  // Tell host, over serial USB, that we are starting
  SendPreStartMsg(board_, cdc);

  // Create baseline brightness ranges for A and B parts of pattern.
  baseline_ = Baseline(board_, cdc, refresh_interval_, pattern_);

  // If not enough brightness separation, tell user, return failure.
  if (baseline_.separation_ < kSeparationNeeded) {
    board_.Type("Not enough AB brightness separation: ");
    baseline_.TypeShort(board_);
    board_.Type(". ");
    return tl::unexpected(false);
  }

  // Setup for AB
  const auto& pattern = pattern_;
  board_.Type(pattern.a_from_sensor);
  board_.Type(pattern.b_from_a);
  board_.Type(pattern.a_from_b);
  board_.delay(impl::Milliseconds(400));

  // Sample the AB transitions

  // Brightness goal the sampler watches for; also sent to host in 'start'.
  const CleanedBright b_goal = baseline_.BGoal();

  /// Log: cache the log level
  auto log_level = Log.getLevel();

  // The monitor's refresh lattice, and the schedule of presses onto it
  RefreshLattice lattice(refresh_interval_, kMonitorRefreshResync);
  const RefreshDelay refresh_delay(board_, lattice, kPasses, kSubIntervals);

  // Set the lattice's refresh start to when we see the monitor's refresh.
  SyncRefreshStart(lattice, b_goal);

  // Type A to B and check brightness, over sub intervals and passes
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

      // Save the press offset within the refresh interval
      hid_times.press_delta_mod_refresh_us =
          lattice.OffsetOf(hid_times.press_us);

      // Collect brightness, stopping if transition completion detected
      auto samp_array =
          SampleArrayLarge(board_, type_pre_us, b_goal, baseline_.direction_);

      // Log loop inner lag
      if (log_level >= LOG_LEVEL_TRACE) {
        Log.traceln("HID press delta from refresh start:     %llu",
                    static_cast<unsigned long long>(
                        (hid_times.press_us - lattice.StartTime()).count()));
      }

      // Send log of Sample vs time to host
      SendAbMsg(board_, cdc, id, sub, pass, hid_times,
                samp_array);  // Takes about 10 ms

      // Store latency in latencies array
      latencies_[id++] = samp_array.latency_;

      // Record to the lattice when the screen actually changed,
      // for this pass's re-sync of the refresh start.
      // `type_pre_us` is the reference the crossing is timed from, so the
      // two compose without a second clock reading.
      // A transition whose window opened already past the goal has no
      // crossing to place, and simply doesn't contribute.
      if (samp_array.has_cross_) {
        lattice.NoteCrossing(type_pre_us + samp_array.cross_us_);
      }

      // Reset with a BA transition
      board_.Type(pattern.a_from_b);
      board_.delay(impl::Milliseconds(400));
    }

    // Re-sync the refresh start to this pass's crossing times.
    if (const auto update = lattice.EndPass(); update) {
      Log.traceln("Refresh start moved by %D us", update->count());
    }
  }  // end of sampling loop

  // Return to center
  board_.Type(pattern.sensor_from_a);
  board_.delay(impl::Milliseconds(400));

  return {};
}

}  // namespace typing_latency_tester
