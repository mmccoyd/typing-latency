// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sampler.h"

#include <ArduinoLog.h>

#include "baseline.h"
#include "config.h"
#include "refresh/delay.h"
#include "report/message.h"
#include "sample/ms_window.h"
#include "sample/sample_array.h"

namespace typing_latency_tester {

// === Sampler ===

namespace {
/// Minimum brightness separation needed between A and B
/// spans the sub-samples saw, in codes.
/// The last two bits of the RawBright are noise,
/// so this is 3 above the noise (3 * 4 = 12).
constexpr CleanedBright kSeparationNeeded = SubSampleFromCodes(RawBright{12});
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

void Sampler::SyncRefreshStart(const RefreshDelay& refresh_delay,
                               CleanedBright b_goal) {
  // Measure a pass's worth of untimed transitions,
  // using the same steps as a normal timed pass,
  // except for the ab message.
  // Use their mean crossing as the start of the refresh interval.
  bool refresh_seeded = false;
  HidTimes hid_times;
  for (auto sub = 0u; sub < kSubIntervals; ++sub) {
    // Wait until the sub interval's slot, with an arbitrary phase until seeded
    std::ignore = refresh_delay.DelayUntil(0, sub);

    // Send A to B keys; measure brightness from the press queue
    hid_times = TypeTimed(pattern_.b_from_a);
    auto sync_sample = SampleArrayLarge(board_, hid_times.press_us, b_goal,
                                        baseline_.direction_);

    // Seed the refresh start with the first crossing and add each to the set
    if (sync_sample.has_cross_) {
      const auto cross_at = hid_times.press_us + sync_sample.cross_us_;
      if (!refresh_seeded) {
        refresh_.SeedStart(cross_at);
        refresh_seeded = true;
      }
      refresh_.NoteCrossing(cross_at);
    }

    // Reset by sending B to A keys
    board_.Type(pattern_.a_from_b);
    board_.delay(impl::SpanMs{400});
  }

  // If no crossing, set the refresh start to the last press
  if (!refresh_seeded) {
    refresh_.SeedStart(hid_times.press_us);
  }

  // Move the start to where the set says the lattice sits
  refresh_.EndSync();
}

tl::expected<void, bool> Sampler::Run(TltPrint& cdc) {
  // Test start time for UART log and CDC stream, as lightweight ID
  const auto test_start = board_.millis();
  Log.infoln("--- Test start at %u ms ---",
             static_cast<uint32_t>(test_start.count()));

  // Tell host, over serial USB, that we are starting
  SendPreStartMsg(board_, cdc, test_start);

  // Measure and report pattern's baseline A and B brightness ranges
  baseline_ = Baseline(board_, pattern_);
  SendStartMsg(board_, cdc, refresh_.SelectedPeriod(), refresh_.StartPeriod(),
               pattern_, baseline_);
  baseline_.RestoreToStart(board_, pattern_);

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
  board_.delay(impl::SpanMs{400});

  // Sample the AB transitions

  // Brightness goal the sampler watches for; also sent to host in 'start'.
  const CleanedBright b_goal = baseline_.BGoal();

  /// Log: cache the log level
  auto log_level = Log.getLevel();

  // The schedule of presses onto the model's refresh lattice
  const RefreshLattice& lattice = refresh_.Lattice();
  const RefreshDelay refresh_delay(board_, lattice, kPasses, kSubIntervals);

  // Set the lattice's refresh start to when we see the monitor's refresh.
  SyncRefreshStart(refresh_delay, b_goal);

  // How long the latest pass end took, as its fit compares all pairs of
  // crossings
  impl::SpanUs pass_end_took{0};

  // Type A to B and check brightness, over sub intervals and passes
  auto id = 0u;
  for (auto pass = 0u; pass < kPasses; ++pass) {
    for (auto sub = 0u; sub < kSubIntervals; ++sub) {
      if (log_level >= LOG_LEVEL_TRACE) {
        Log.traceln("\r\n === Starting AB for sub %u pass %u ===", sub, pass);
      }

      // Delay until desired monitor refresh sub interval, note that time
      std::ignore =
          refresh_delay.DelayUntil(pass, sub);  // ignore the target offset
      auto press_schedule = board_.micros();

      // Send A to B keys, record the press queue time for the first key
      HidTimes hid_times = TypeTimed(pattern.b_from_a);

      // Save the press offset within the refresh interval
      hid_times.press_delta_mod_refresh_us =
          lattice.OffsetOf(hid_times.press_us);

      // Collect brightness from the press queue, stopping once the
      // transition completes. `Type` has blocked past the queue time,
      // so the first windows come from the ADC stream's history.
      auto samp_array = SampleArrayLarge(board_, hid_times.press_us, b_goal,
                                         baseline_.direction_);

      // Log loop inner lag
      if (log_level >= LOG_LEVEL_TRACE) {
        Log.traceln("HID press delta from refresh start:     %llu",
                    static_cast<unsigned long long>(
                        (hid_times.press_us - lattice.StartTime()).count()));
      }

      // Send log of Sample vs time to host
      SendAbMsg(board_, cdc, id, sub, pass, press_schedule, hid_times,
                samp_array);  // Takes about 10 ms

      // Store latency in latencies array
      latencies_[id++] = samp_array.latency_;

      // Record to the lattice when the screen actually changed,
      // for this pass's re-sync of the refresh start.
      // The press queue is the reference the crossing is timed from, so
      // the two compose without a second clock reading.
      // A transition whose window opened already past the goal has no
      // crossing to place, and simply doesn't contribute.
      if (samp_array.has_cross_) {
        refresh_.NoteCrossing(hid_times.press_us + samp_array.cross_us_);
      }

      // Reset with a BA transition
      board_.Type(pattern.a_from_b);
      board_.delay(impl::SpanMs{400});
    }

    // Update the refresh model, possibly changing the refresh lattice.
    // Timed, as the fit is the run's largest compute cost; a pass end takes
    // milliseconds, so the clock difference narrows to a span.
    const auto end_begin = board_.micros();
    refresh_.EndPass(pass);
    pass_end_took =
        std::chrono::duration_cast<impl::SpanUs>(board_.micros() - end_begin);
  }  // end of sampling loop

  refresh_.LogFit(pass_end_took);

  // Return to center
  board_.Type(pattern.sensor_from_a);
  board_.delay(impl::SpanMs{400});

  return {};
}

}  // namespace typing_latency_tester
