// The core measurement logic for typing latency.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_

#include <array>
#include <expected>
#include <optional>

#include "baseline.h"
#include "config.h"
#include "data_types.h"
#include "pal/board.h"
#include "pal/print.h"
#include "pattern/pattern.h"
#include "refresh/delay.h"
#include "refresh/model.h"
#include "sample/latency.h"
#include "sample/sample_array.h"
#include "sample/util.h"

namespace typing_latency_tester {

// Measures latency (once or many) of AB and BA transitions.
class Sampler {
 public:
  /// A run's latencies, one per transition in order.
  using Latencies =
      std::array<std::optional<impl::SpanMs>, kABTransitionsToTime>;
  /// A run's latency fail reasons, one per transition in order.
  using LatencyFails =
      std::array<std::optional<LatencyFail>, kABTransitionsToTime>;

  /// Constructs by saving arguments.
  ///
  /// Presses start on `earlier_fit_period` when a test fitted one, else on
  /// the selected period.
  explicit Sampler(
      Board& board,
      impl::MicrosecondsF selected_period,  /// Selected refresh period
      std::optional<impl::MicrosecondsF> earlier_fit_period,
      const Pattern& pattern)  /// AB pattern to test with
      : board_(board),
        refresh_model_(selected_period, earlier_fit_period,
                       kAdaptToMonitorRefresh),
        pattern_(pattern),
        baseline_() {}

  /// Runs multiple AB transitions, after finding base ranges.
  ///
  /// Fails with the baseline's `GoalFail` when the baseline gives nothing
  /// to time against, having timed no transitions.
  ///
  /// # Internally
  ///
  /// - Find A and B brightness ranges
  /// - Sync to the monitor refresh with a pass's worth of untimed transitions
  /// - Type A to B, measuring latency, spanning the refresh interval
  /// - Send detailed data and update summary data
  /// - Update the refresh model after each pass, from its goal crossings
  [[nodiscard]] std::expected<void, GoalFail> Run(TltPrint& cdc);

  // Accessors

  [[nodiscard]] const Pattern& pattern() const { return pattern_; }
  [[nodiscard]] const Baseline& baseline() const { return baseline_; }
  /// Each transition's latency, empty where it placed none.
  [[nodiscard]] const Latencies& latencies() const { return latencies_; }
  /// Why each transition placed no latency.
  ///
  /// Set exactly where its latency is empty.
  [[nodiscard]] const LatencyFails& latency_fails() const {
    return latency_fails_;
  }
  /// The monitor refresh as the run saw it: its periods, source, and fit.
  [[nodiscard]] const RefreshModel& refresh_model() const {
    return refresh_model_;
  }

 private:
  /// Samples one AB transition.
  ///
  /// A separate class to focus on what's needed during the sampling.
  class ABSampler {
   public:
    /// Constructs by storing arguments.
    ABSampler(Sampler& sampler, int log_level, CleanedBright b_goal,
              Direction direction, RefreshDelay const& refresh_delay,
              RefreshLattice const& lattice, TltPrint& cdc)
        : log_level_(log_level),
          pattern_(sampler.pattern_),
          b_goal_(b_goal),
          direction_(direction),
          refresh_delay_(refresh_delay),
          lattice_(lattice),

          board_(sampler.board_),
          refresh_model_(sampler.refresh_model_),
          cdc_(cdc) {}

    /// Samples and reports one AB transition, filling `samples` with it.
    ///
    /// Returns its latency, or empty with `samples.latency().fail` saying
    /// why there's none. A `kNeverCrossed` returns a latency floor.
    [[nodiscard]] std::optional<impl::SpanMs> Sample(uint32_t pass,
                                                     uint32_t sub, uint32_t id,
                                                     SampleArrayLarge& samples);

   private:
    // Const references and data
    int const log_level_;
    Pattern const& pattern_;
    CleanedBright const b_goal_;
    Direction const direction_;
    RefreshDelay const& refresh_delay_;
    RefreshLattice const& lattice_;
    // Modified
    Board& board_;
    RefreshModel& refresh_model_;
    TltPrint& cdc_;
  };

  /// Seeds the refresh model's start from a pass's worth of B goal crossings.
  ///
  /// The crossings are of untimed AB transitions, each reset to A and settled.
  ///
  /// A full pass is used so the measurement is spaced like an extra pass
  /// just before pass 0.
  /// That way how pass 0 is spaced, based on the pre pass,
  /// matches how pass n is spaced, based on pass n - 1.
  /// It also creates a better start estimate than using just one crossing.
  ///
  /// Each transition refills `sync_samples`.
  void SyncRefreshStart(const RefreshDelay& refresh_delay, CleanedBright b_goal,
                        SampleArrayLarge& sync_samples);

  Board& board_;
  /// The monitor's refresh lattice, crossings, and period fit.
  RefreshModel refresh_model_;
  const Pattern& pattern_;
  struct Baseline baseline_;
  Latencies latencies_;
  LatencyFails latency_fails_;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_
