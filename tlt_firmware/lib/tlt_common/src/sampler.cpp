// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sampler.h"

#include <ArduinoLog.h>

#include "baseline.h"
#include "config.h"
#include "data_types.h"
#include "pal/board.h"
#include "pattern/key_seq.h"
#include "pattern/pattern.h"
#include "refresh/delay.h"
#include "report/message.h"
#include "sample/sample_array.h"
#include "util/hid_times.h"

namespace typing_latency_tester {

// === Sampler ===

namespace {
/// Types keys, saving timestamps for the first key.
[[nodiscard]] HidTimes TypeTimed(Board& board, const KeySeq& keys) {
  // Save timestamps for the first key, type them all
  bool is_first = true;
  HidTimes ret_val;

  // Type each key
  for (auto k : keys) {
    HidTimes times = board.Type(k);
    if (is_first) {
      ret_val = times;
      is_first = false;
    }
  }
  return ret_val;
}
}  // namespace

void Sampler::SyncRefreshStart(const RefreshDelay& refresh_delay,
                               CleanedBright b_goal,
                               SampleArrayLarge& sync_samples) {
  // Measure a pass's worth of untimed transitions,
  // using the same steps as a normal timed pass,
  // except for the ab message.
  // Use their mean crossing as the start of the refresh interval.
  bool refresh_seeded = false;
  HidTimes hid_times;
  for (auto sub = 0u; sub < kSubIntervals; ++sub) {
    // Wait until the subinterval's slot, with an arbitrary phase until seeded
    std::ignore = refresh_delay.DelayUntil(0, sub);

    // Send A to B keys; measure brightness from the press queue
    hid_times = TypeTimed(board_, pattern_.b_from_a);
    sync_samples.Fill(board_, hid_times.press_us, b_goal,
                      baseline_.direction());

    // Seed the refresh start with the first crossing and add each to the set
    if (sync_samples.latency().cross_us) {
      const auto cross_at =
          hid_times.press_us + *sync_samples.latency().cross_us;
      if (!refresh_seeded) {
        refresh_model_.SeedStart(cross_at);
        refresh_seeded = true;
      }
      refresh_model_.NoteCrossing(cross_at);
    }

    // Reset by sending B to A keys
    board_.Type(pattern_.a_from_b);
    board_.delay(impl::SpanMs{400});
  }

  // If no crossing, set the refresh start to the last press
  if (!refresh_seeded) {
    refresh_model_.SeedStart(hid_times.press_us);
  }

  // Move the start to where the set says the lattice sits
  refresh_model_.EndSync();
}

std::optional<impl::SpanMs> Sampler::ABSampler::Sample(
    uint32_t pass, uint32_t sub, uint32_t id, SampleArrayLarge& samples) {
  // Delay until desired monitor refresh subinterval, note when it returns
  std::ignore =
      refresh_delay_.DelayUntil(pass, sub);  // ignore the target offset
  auto press_delay_end = board_.micros();

  // Send A to B keys, record the press queue time for the first key
  HidTimes hid_times = TypeTimed(board_, pattern_.b_from_a);

  // Save the press offset within the refresh interval
  hid_times.press_delta_mod_refresh_us = lattice_.OffsetOf(hid_times.press_us);

  // Collect brightness from the press queue, stopping once the
  // transition completes. `Type` has blocked past the queue time,
  // so the first windows come from the ADC stream's history.
  samples.Fill(board_, hid_times.press_us, b_goal_, direction_);

  // Log loop inner lag
  if (log_level_ >= LOG_LEVEL_TRACE) {
    Log.traceln("HID press delta from refresh start:     %u",
                static_cast<uint32_t>(
                    (hid_times.press_us - lattice_.start_time()).count()));
  }

  // Send log of Sample vs time to host
  SendAbMsg(board_, cdc_, id, sub, pass, press_delay_end, hid_times,
            samples);  // Takes about 10 ms

  // Record to the lattice when the screen actually changed,
  // for this pass's resync of the refresh start.
  // The press queue is the reference the crossing is timed from, so
  // the two compose without a second clock reading.
  // A transition with no crossing after the press, as when its window
  // opened already past the goal, simply doesn't contribute.
  if (samples.latency().cross_us) {
    refresh_model_.NoteCrossing(hid_times.press_us +
                                *samples.latency().cross_us);
  }

  // Reset with a BA transition
  board_.Type(pattern_.a_from_b);
  board_.delay(impl::SpanMs{400});

  return samples.latency().span;
}

std::expected<void, GoalFail> Sampler::Run(TltPrint& cdc) {
  // Test start time for UART log and CDC stream, as lightweight ID
  const auto test_start = board_.millis();
  Log.infoln("--- Test start at %u ms ---",
             static_cast<uint32_t>(test_start.count()));

  // Tell host, over serial USB, that we are starting
  SendPreStartMsg(board_, cdc, test_start);

  // Measure and report pattern's baseline A and B brightness ranges
  baseline_ = Baseline(board_, pattern_);
  SendStartMsg(board_, cdc, refresh_model_.selected_period(),
               refresh_model_.start_period(), pattern_, baseline_);
  baseline_.RestoreToStart(board_, pattern_);

  // If the baseline gives nothing to time against, tell user, return failure.
  // The start message has already told the host why.
  if (baseline_.goal_fail()) {
    baseline_.TypeGoalFailReport(board_);
    return std::unexpected(*baseline_.goal_fail());
  }

  // Setup for AB
  const auto& pattern = pattern_;
  board_.Type(pattern.a_from_sensor);
  board_.Type(pattern.b_from_a);
  board_.Type(pattern.a_from_b);
  board_.delay(impl::SpanMs{400});

  // Sample the AB transitions

  // Brightness goal the sampler watches for; also sent to host in 'start'.
  // A baseline with no goal has a goal_fail_, so stopped the run above.
  const CleanedBright b_goal = *baseline_.BGoal();

  // Log: cache the log level.
  auto log_level = Log.getLevel();

  // The schedule of presses onto the model's refresh lattice
  const RefreshLattice& lattice = refresh_model_.lattice();
  const RefreshDelay refresh_delay(board_, lattice, kPasses, kSubIntervals);

  // The transition buffer, static so its size is reserved by the build;
  // SyncRefreshStart and each Sample borrow it in turn.
  static constinit SampleArrayLarge transition_samples;

  // Set the lattice's refresh start to when we see the monitor's refresh.
  SyncRefreshStart(refresh_delay, b_goal, transition_samples);

  // How long the latest pass end took, as its fit compares all pairs of
  // crossings
  impl::SpanUs pass_end_took{0};

  // Tools needed for one AB sample
  auto ab_sampler = ABSampler(*this, log_level, b_goal, baseline_.direction(),
                              refresh_delay, lattice, cdc);

  // Type A to B and check brightness, over subintervals and passes
  auto id = 0u;
  for (auto pass = 0u; pass < kPasses; ++pass) {
    for (auto sub = 0u; sub < kSubIntervals; ++sub) {
      if (log_level >= LOG_LEVEL_TRACE) {
        Log.traceln("\r\n === Starting AB for sub %u pass %u ===", sub, pass);
      }
      // Sample one AB, report, and store its latency, or why it has none
      latencies_[id] = ab_sampler.Sample(pass, sub, id, transition_samples);
      latency_fails_[id] = transition_samples.latency().fail;
      id++;
    }

    // Update the refresh model, possibly changing the refresh lattice.
    // Timed, as the fit is the run's largest compute cost; a pass end takes
    // milliseconds, so the clock difference narrows to a span.
    const auto end_begin = board_.micros();
    refresh_model_.EndPass(pass);
    pass_end_took =
        std::chrono::duration_cast<impl::SpanUs>(board_.micros() - end_begin);
  }  // end of sampling loop

  refresh_model_.LogFit(pass_end_took);

  // Return to sensor position
  board_.Type(pattern.sensor_from_a);
  board_.delay(impl::SpanMs{400});

  return {};
}

}  // namespace typing_latency_tester
