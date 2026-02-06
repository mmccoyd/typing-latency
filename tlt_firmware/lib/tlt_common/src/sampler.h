// The core logic for measuring typing latency.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_

#include <Print.h>

#include <array>

#include "baseline.h"
#include "pal/sensor.h"
#include "system/chrono.h"
#include "system/expected.h"

namespace typing_latency_tester {

// Measures latency (once or many) of AB and BA transitions.
class Sampler {
 public:
  /// Save arguments
  explicit Sampler(const Sensor& sensor,
                   const Pattern& pattern)  /// AB pattern to test with
      : sensor_(sensor), pattern_(pattern), baseline_() {}

  /// Run multiple AB transitions, after finding base ranges
  our::expected<void, bool> Run(Print& cdc);

  static constexpr int cycles_ = 20;  /// Cycles of AB BA to sample

  // Getters

  const Pattern& GetPattern() const { return pattern_; }
  const Baseline& GetBaseline() const { return baseline_; }
  const std::array<impl::Milliseconds, Sampler::cycles_>& GetLatencies() const {
    return latencies_;
  }

 private:
  const Sensor& sensor_;
  const class Pattern& pattern_;
  struct Baseline baseline_;
  std::array<impl::Milliseconds, cycles_> latencies_;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SAMPLER_H_
