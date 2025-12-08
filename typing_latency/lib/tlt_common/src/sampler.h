//
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_SAMPLER_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_SAMPLER_H_

#include <array>

#include "board/sensor.h"
#include "probe.h"
#include "system/chrono.h"
#include "system/expected.h"
#include "util/sample_array.h"

namespace typing_latency_tester {

// Measures latency (once or many) of AB and BA transitions.
class Sampler {
 public:
  /// Save arguments
  explicit Sampler(const Sensor& sensor,
                   const Pattern& pattern)  /// AB pattern to test with
      : sensor_(sensor), pattern_(pattern), probe_() {}

  /// Run multiple AB transitions, after finding base ranges
  our::expected<void, bool> Run();

  static constexpr int cycles_ = 20;  /// Cycles of AB BA to sample

  // Getters

  const Pattern& GetPattern() const { return pattern_; }
  const Probe& GetProbe() const { return probe_; }
  const SampleArrayLarge& GetArrayLast() const { return sample_last_; }
  const std::array<impl::Milliseconds, Sampler::cycles_>& GetLatencies() const {
    return latencies_;
  }

 private:
  const Sensor& sensor_;
  const class Pattern& pattern_;
  struct Probe probe_;
  SampleArrayLarge sample_last_;
  std::array<impl::Milliseconds, cycles_> latencies_;
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_SAMPLER_H_
