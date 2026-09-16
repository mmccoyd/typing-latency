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

namespace typing_latency_tester {

// Measures latency (once or many) of AB and BA transitions.
class Sampler {
 public:
  /// Save arguments
  explicit Sampler(Board& board,
                   float refresh_hz,        /// Monitor refresh rate to sync to
                   const Pattern& pattern)  /// AB pattern to test with
      : board_(board),
        refresh_hz_(refresh_hz),
        pattern_(pattern),
        baseline_() {}

  /// Run multiple AB transitions, after finding base ranges
  ///
  /// # Internally
  ///
  /// - Find A and B brightness ranges
  /// - Type A to B, measuring latency, spanning the refresh interval
  /// - Send detailed data and update summary data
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

  Board& board_;
  const float refresh_hz_;
  const Pattern& pattern_;
  struct Baseline baseline_;
  std::array<impl::Milliseconds, kABTransitionsToTime> latencies_;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_
