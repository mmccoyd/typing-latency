//
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_SAMPLER_H_
#define TYPING_LATENCY_SRC_SAMPLER_H_

#include <array>
#include <functional>

#include "probe.h"
#include "system/chrono.h"
#include "system/expected.h"
#include "util/sample.h"
#include "util/util.h"

namespace typing_latency_tester {

// Measures latency (once or many) of AB and BA transitions.
class Sampler {
 public:
  /// Save arguments
  explicit Sampler(const Pattern& pattern)  /// AB pattern to test with
      : pattern_(pattern), probe_() {}

  static constexpr int cycles_ = 8;         /// cycles of AB BA to sample
  static constexpr int samples_max_ = 200;  /// samples per transition

  // Run multiple AB BA transitions, after finding base ranges
  our::expected<void, bool> Run();
  /// Print to Serial and Keyboard
  void Report();

 private:
  const Pattern& pattern_;
  Probe probe_;

  std::array<SampleArray, cycles_> samples_ab_;
  std::array<impl::Milliseconds, cycles_> samples_enter_ab_final_;
};

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_SAMPLER_H_
