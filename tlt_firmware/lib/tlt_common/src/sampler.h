// The core measurement logic for typing latency.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_

#include <tl/expected.h>

#include <array>
#include <optional>

#include "baseline.h"
#include "config.h"
#include "data_types.h"
#include "pal/board.h"
#include "pal/print.h"
#include "pattern/key.h"
#include "refresh/crossing_window.h"
#include "refresh/delay.h"
#include "refresh/fit.h"
#include "refresh/lattice.h"
#include "util/hid_times.h"

namespace typing_latency_tester {

/// Where the period a run schedules its presses against came from.
///
/// A run starts on the selected rate's period or an earlier test's fit, and
/// the first pass that adopts a fit moves it to this run's fit for good.
enum class PeriodSource {
  kSelected,
  kEarlierFit,
  kFit,
};

// Measures latency (once or many) of AB and BA transitions.
class Sampler {
 public:
  /// Construct by saving arguments.
  ///
  /// Presses start on `earlier_fit_period` when a test fitted one, else on
  /// the selected period.
  explicit Sampler(
      Board& board,
      impl::MicrosecondsF selected_period,  /// Selected refresh period
      std::optional<impl::MicrosecondsF> earlier_fit_period,
      const Pattern& pattern)  /// AB pattern to test with
      : board_(board),
        selected_period_(selected_period),
        start_period_(earlier_fit_period.value_or(selected_period)),
        start_source_(earlier_fit_period ? PeriodSource::kEarlierFit
                                         : PeriodSource::kSelected),
        pattern_(pattern),
        baseline_() {}

  /// Run multiple AB transitions, after finding base ranges
  ///
  /// # Internally
  ///
  /// - Find A and B brightness ranges
  /// - Sync to the monitor refresh with a pass's worth of untimed transitions
  /// - Type A to B, measuring latency, spanning the refresh interval
  /// - Send detailed data and update summary data
  /// - Re-sync the refresh start each pass from the pass's goal crossings
  /// - Fit the refresh period from the latest goal crossings each pass,
  ///   and schedule on it once it's good enough
  tl::expected<void, bool> Run(TltPrint& cdc);

  // Getters

  [[nodiscard]] const Pattern& GetPattern() const { return pattern_; }
  [[nodiscard]] const Baseline& GetBaseline() const { return baseline_; }
  [[nodiscard]] const std::array<impl::Milliseconds, kABTransitionsToTime>&
  GetLatencies() const {
    return latencies_;
  }
  /// The period fitted by the run's end, if still good enough to start from.
  [[nodiscard]] std::optional<impl::MicrosecondsF> GetFittedPeriod() const {
    return fitted_period_;
  }
  /// The period the run's last presses were scheduled against.
  [[nodiscard]] impl::MicrosecondsF GetFinalPeriod() const {
    return final_period_;
  }
  /// Where that final period came from.
  [[nodiscard]] PeriodSource GetFinalPeriodSource() const {
    return final_source_;
  }
  /// The fit of the run's latest crossings, good enough to adopt or not.
  [[nodiscard]] const std::optional<RefreshFit>& GetRefreshFit() const {
    return refresh_fit_;
  }

 private:
  /// Type keys, saving timestamps for the first key
  [[nodiscard]] HidTimes TypeTimed(const KeySeq& keys);

  /// Add a B goal crossing to the lattice's pass set and the fit's window.
  void NoteCrossing(RefreshLattice& lattice, impl::Microseconds cross_at);

  /// Set the lattice's refresh start from the B goal crossings of a pass's
  /// worth of untimed AB transitions, each reset to A and settled.
  ///
  /// A full pass is used so the measurement is spaced like an extra pass
  /// just before pass 0.
  /// That way how pass 0 is spaced, based on the pre pass,
  /// matches how pass n is spaced, based on pass n - 1.
  /// It also creates a better start estimate than using just one crossing.
  void SyncRefreshStart(RefreshLattice& lattice,
                        const RefreshDelay& refresh_delay,
                        CleanedBright b_goal);

  Board& board_;
  /// Monitor refresh period the user selected, which bounds any fit.
  const impl::MicrosecondsF selected_period_;
  /// Period the run schedules its presses against until it adopts a fit.
  const impl::MicrosecondsF start_period_;
  /// Where `start_period_` came from.
  const PeriodSource start_source_;
  const Pattern& pattern_;
  struct Baseline baseline_;
  std::array<impl::Milliseconds, kABTransitionsToTime> latencies_;
  /// The run's latest B goal crossings, for the refresh period fit.
  CrossingWindow crossings_;
  /// See `GetFittedPeriod`.
  std::optional<impl::MicrosecondsF> fitted_period_;
  /// See `GetFinalPeriod`.
  impl::MicrosecondsF final_period_{0.0};
  /// See `GetFinalPeriodSource`.
  PeriodSource final_source_{PeriodSource::kSelected};
  /// See `GetRefreshFit`.
  std::optional<RefreshFit> refresh_fit_;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_
