// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sampler.h"

#include <ArduinoLog.h>

#include <optional>

#include "baseline.h"
#include "config.h"
#include "refresh/delay.h"
#include "refresh/lattice.h"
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

void Sampler::NoteCrossing(RefreshLattice& lattice,
                           impl::Microseconds cross_at) {
  lattice.NoteCrossing(cross_at);
  crossings_.Note(cross_at);
}

void Sampler::SyncRefreshStart(RefreshLattice& lattice,
                               const RefreshDelay& refresh_delay,
                               CleanedBright b_goal) {
  // Measure a pass's worth of untimed transitions,
  // using the same steps as a normal timed pass,
  // except for the ab message.
  // Use their mean crossing as the start of the refresh interval.
  bool lattice_started = false;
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
      if (!lattice_started) {
        lattice.SetStart(cross_at);
        lattice_started = true;
      }
      NoteCrossing(lattice, cross_at);
    }

    // Reset by sending B to A keys
    board_.Type(pattern_.a_from_b);
    board_.delay(impl::Milliseconds(400));
  }

  // If no crossing, set the refresh start to the last press
  if (!lattice_started) {
    lattice.SetStart(hid_times.press_us);
  }

  // Move the start to where the set says the lattice sits
  std::ignore = lattice.EndPass();
}

tl::expected<void, bool> Sampler::Run(TltPrint& cdc) {
  Log.traceln("--- Run start ---");

  // This run's crossings start the fit over
  crossings_ = CrossingWindow{};
  fitted_period_.reset();
  refresh_fit_.reset();
  final_source_ = start_source_;

  // Tell host, over serial USB, that we are starting
  SendPreStartMsg(board_, cdc);

  // Create baseline brightness ranges for A and B parts of pattern.
  baseline_ = Baseline(board_, cdc, selected_period_, start_period_, pattern_);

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
  RefreshLattice lattice(start_period_, kMonitorRefreshResync);
  const RefreshDelay refresh_delay(board_, lattice, kPasses, kSubIntervals);

  // Set the lattice's refresh start to when we see the monitor's refresh.
  SyncRefreshStart(lattice, refresh_delay, b_goal);

  // The pass whose end first put the lattice on the fit, for the log
  std::optional<size_t> first_adopted_pass;
  // Whether the latest pass end's fit was adopted
  bool adopted = false;
  // How long the latest fit took, as it compares all pairs of crossings
  impl::Microseconds fit_took{0};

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

      // Send A to B keys, noting when the press was scheduled for
      auto press_schedule = board_.micros();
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
        NoteCrossing(lattice, hid_times.press_us + samp_array.cross_us_);
      }

      // Reset with a BA transition
      board_.Type(pattern.a_from_b);
      board_.delay(impl::Milliseconds(400));
    }

    // The period this pass's presses used, before the fit below can replace
    // it. The last pass's is the run's final period.
    final_period_ = lattice.Period();

    // Re-sync the refresh start to this pass's crossing times.
    if (const auto update = lattice.EndPass(); update) {
      Log.traceln("Refresh start moved by %D us", update->count());
    }

    // Fit the refresh period from the latest crossings, and once the fit is
    // good enough, put the lattice on it. Its line replaces that move, so a
    // bad pass doesn't pull the lattice off.
    const auto fit_begin = board_.micros();
    refresh_fit_ = crossings_.Fit(start_period_);
    fit_took = board_.micros() - fit_begin;
    adopted = refresh_fit_ && refresh_fit_->IsAdoptable(selected_period_) &&
              lattice.Adopt(refresh_fit_->period, refresh_fit_->line_end);
    if (adopted && !first_adopted_pass) {
      first_adopted_pass = pass;
    }
  }  // end of sampling loop

  // Once any pass adopted, the lattice stayed on this run's fit: a later pass
  // whose fit wasn't adoptable left it where the last adoption put it.
  if (first_adopted_pass) {
    final_source_ = PeriodSource::kFit;
  }

  // Offer the period the lattice ended on, for later runs to start from.
  // Adopted at the last pass end means still good, and tracking on.
  if (adopted) {
    fitted_period_ = refresh_fit_->period;
  }

  // Log what the run's last fit saw
  Log.infoln("Refresh fit: started from period %D us", start_period_.count());
  if (refresh_fit_) {
    refresh_fit_->LogObserved();
  } else {
    Log.infoln("Refresh fit: none, from %u crossings",
               static_cast<unsigned>(crossings_.Count()));
  }
  Log.infoln("Refresh fit: took %u us",
             static_cast<unsigned>(fit_took.count()));
  if (first_adopted_pass) {
    Log.infoln("Refresh fit: adopted from the end of pass %u",
               static_cast<unsigned>(*first_adopted_pass));
  } else {
    Log.infoln("Refresh fit: never adopted");
  }

  // Return to center
  board_.Type(pattern.sensor_from_a);
  board_.delay(impl::Milliseconds(400));

  return {};
}

}  // namespace typing_latency_tester
