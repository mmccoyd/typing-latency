// The core measurement logic for typing latency.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_

#include <tl/expected.h>

#include <array>

#include "baseline.h"
#include "config.h"
#include "data_types.h"
#include "pal/board.h"
#include "pal/print.h"
#include "pattern/key.h"
#include "util/hid_times.h"
#include "util/refresh_delay.h"

namespace typing_latency_tester {

// Measures latency (once or many) of AB and BA transitions.
class Sampler {
 public:
  /// Save arguments
  explicit Sampler(Board& board,
                   double refresh_interval_us,  /// Monitor refresh to sync to
                   const Pattern& pattern)      /// AB pattern to test with
      : board_(board),
        refresh_interval_us_(refresh_interval_us),
        pattern_(pattern),
        baseline_() {}

  /// Run multiple AB transitions, after finding base ranges
  ///
  /// # Internally
  ///
  /// - Find A and B brightness ranges
  /// - Sync to the monitor refresh with one untimed transition
  /// - Type A to B, measuring latency, spanning the refresh interval
  /// - Send detailed data and update summary data
  /// - Re-anchor the refresh start each pass from the pass's goal crossings
  tl::expected<void, bool> Run(TltPrint& cdc);

  // Getters

  [[nodiscard]] const Pattern& GetPattern() const { return pattern_; }
  [[nodiscard]] const Baseline& GetBaseline() const { return baseline_; }
  [[nodiscard]] const std::array<impl::Milliseconds, kABTransitionsToTime>&
  GetLatencies() const {
    return latencies_;
  }

 private:
  /// Type keys, saving timestamps for the first key
  [[nodiscard]] HidTimes TypeTimed(const KeySeq& keys);

  /// Set the refresh interval start from one untimed AB transition's
  /// B goal crossing, then reset to A and settle.
  void SyncRefreshStart(RefreshDelay& refresh_delay, Brightness b_goal);

  /// Move the refresh start by the mean of a pass's crossing residuals,
  /// when there are at least two and they agree.
  ///
  /// Only adjusts the phase; the refresh interval length doesn't change.
  void TrackRefreshStart(RefreshDelay& refresh_delay, const double* resid_us,
                         size_t count);

  Board& board_;
  /// Monitor refresh interval the run schedules its presses against.
  const double refresh_interval_us_;
  const Pattern& pattern_;
  struct Baseline baseline_;
  std::array<impl::Milliseconds, kABTransitionsToTime> latencies_;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_
