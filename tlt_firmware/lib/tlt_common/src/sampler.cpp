// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sampler.h"

#include <ArduinoLog.h>

#include <numeric>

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

/// Widest spread of a pass's crossing offsets that still reads as on-lattice.
///
/// Real crossings scatter about 200 µs RMS about the lattice. A wrong Hz
/// selection spreads them across the whole frame.
constexpr double kMaxTrackSpreadUs = 1000.0;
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

void Sampler::SyncRefreshStart(RefreshDelay& refresh_delay, Brightness b_goal) {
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
  refresh_delay.SetStart(type_pre_us + ((sync_sample.has_cross_)
                                            ? sync_sample.cross_us_
                                            : impl::Milliseconds(0)));

  board_.delay(impl::Milliseconds(400));
}

void Sampler::TrackRefreshStart(RefreshDelay& refresh_delay,
                                const double* resid_us, size_t count) {
  // One crossing has no spread to judge by, so it can't vouch for itself.
  if (count < 2) {
    return;
  }

  // Skip if residuals are too spread apart.
  // Only a tight set is on the lattice. A wrong Hz selection scatters the
  // offsets across the frame, and so does a set straddling the half-frame
  // mark, where the signs disagree.
  const auto [low, high] = std::minmax_element(resid_us, resid_us + count);
  if (*high - *low > kMaxTrackSpreadUs) {
    return;
  }

  // Resync to the refresh start, partially because of `B` crossing jitter.
  const double mean = std::accumulate(resid_us, resid_us + count, 0.0) / count;
  const auto adjust = mean * 0.2;
  refresh_delay.AdjustStart(adjust);
  Log.traceln("Refresh start moved by %D us", adjust);
}

tl::expected<void, bool> Sampler::Run(TltPrint& cdc) {
  Log.traceln("--- Run start ---");

  // Tell host, over serial USB, that we are starting
  SendPreStartMsg(board_, cdc);

  // Create baseline brightness ranges for A and B parts of pattern.
  baseline_ = Baseline(board_, cdc, refresh_interval_us_, pattern_);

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
  const Brightness b_goal = baseline_.BGoal();

  /// Log: cache the log level
  auto log_level = Log.getLevel();

  // Helper to sync within monitor refresh interval
  auto refresh_delay =
      RefreshDelay(board_, refresh_interval_us_, kPasses, kSubIntervals);

  // Set our refresh interval start to when the monitor's refresh reaches us.
  SyncRefreshStart(refresh_delay, b_goal);

  // Type A to B and check brightness, over sub intervals and passes
  auto id = 0u;
  for (auto pass = 0u; pass < kPasses; ++pass) {
    // This pass's crossings' signed offsets from the moving refresh start
    std::array<double, kSubIntervals> pass_resid_us{};
    size_t pass_resid_cnt = 0;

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
          SampleArrayLarge(board_, type_pre_us, b_goal, baseline_.direction_);

      // Log loop inner lag
      if (log_level >= LOG_LEVEL_TRACE) {
        Log.traceln(
            "HID press delta from refresh start:     %llu",
            static_cast<unsigned long long>(
                (hid_times.press_us - refresh_delay.GetStartTime()).count()));
      }

      // Send log of Sample vs time to host
      SendAbMsg(board_, cdc, id, sub, pass, hid_times,
                samp_array);  // Takes about 10 ms

      // Store latency in latencies array
      latencies_[id++] = samp_array.latency_;

      // Keep when the screen actually changed:
      // from the moving start for this pass's re-anchoring.
      // `type_pre_us` is the reference the crossing is timed from, so the
      // two compose without a second clock reading.
      // A transition whose window opened already past the goal has no
      // crossing to place, and simply doesn't contribute.
      if (samp_array.has_cross_) {
        const auto cross_at = type_pre_us + samp_array.cross_us_;
        pass_resid_us[pass_resid_cnt++] = refresh_delay.ResidualOf(cross_at);
      }

      // Reset with a BA transition
      board_.Type(pattern.a_from_b);
      board_.delay(impl::Milliseconds(400));
    }

    // Re-anchor the refresh interval start to this pass's crossing times.
    if (kMonitorRefreshResyncStart) {
      TrackRefreshStart(refresh_delay, pass_resid_us.data(), pass_resid_cnt);
    }
  }  // end of sampling loop

  // Return to center
  board_.Type(pattern.sensor_from_a);
  board_.delay(impl::Milliseconds(400));

  return {};
}

}  // namespace typing_latency_tester
