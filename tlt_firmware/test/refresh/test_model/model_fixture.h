// Shared GoogleTest fixture for RefreshModel tests.
//
// A simulated monitor a few hundred ppm off the selected rate feeds the model
// a sync pass and timed passes of exact crossings, as `Sampler::Run` would.
// No board: the model is pure bookkeeping on crossing times.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_TEST_REFRESH_TEST_MODEL_MODEL_FIXTURE_H_
#define TLT_FIRMWARE_TEST_REFRESH_TEST_MODEL_MODEL_FIXTURE_H_

#include <gtest/gtest.h>

#include <cmath>
#include <cstddef>
#include <cstdint>

#include "data_types.h"
#include "refresh/model.h"

namespace typing_latency_tester {

/// The selected rate, 100 Hz.
constexpr impl::MicrosecondsF kSelected100Hz{10'000.0};

/// The monitor's real period, 300 ppm slow of the label, within adoption range.
constexpr double kMonitorPeriodUs = 10'003.0;

/// Time between a run's transitions, about what a real one takes.
constexpr uint64_t kTransitionGapUs = 520'000;

/// Transitions per pass, as a run's subintervals.
constexpr size_t kSubs = 3;

/// A run against the simulated monitor, pressing a key every transition.
class RefreshModelFixture : public ::testing::Test {
 protected:
  /// Adapting unless a derived fixture says otherwise.
  explicit RefreshModelFixture(bool adapt = true)
      : model{kSelected100Hz, std::nullopt, adapt} {}

  /// Model as a first run: no earlier fit, so it starts on the selected period.
  RefreshModel model;

  /// Runs the sync pass: seeds at its first crossing, notes all, ends the sync.
  void Sync() {
    const auto first = NextCrossing();
    model.SeedStart(first);
    model.NoteCrossing(first);
    for (size_t sub = 1; sub < kSubs; ++sub) {
      model.NoteCrossing(NextCrossing());
    }
    model.EndSync();
  }

  /// Runs a timed pass, numbered as a run would: notes its crossings, ends it.
  void Pass(size_t pass) {
    for (size_t sub = 0; sub < kSubs; ++sub) {
      model.NoteCrossing(NextCrossing());
    }
    model.EndPass(pass);
  }

  /// Runs a pass of crossings scattered across the frame, off any lattice.
  ///
  /// Each lands a different quarter frame late, so the pass neither resyncs
  /// the phase nor sits on the fit's line.
  void ScatteredPass(size_t pass) {
    for (size_t sub = 0; sub < kSubs; ++sub) {
      const auto quarter = impl::Microseconds{
          static_cast<uint64_t>(std::llround(kMonitorPeriodUs / 4))};
      model.NoteCrossing(NextCrossing() + (sub + 1) * quarter);
    }
    model.EndPass(pass);
  }

  /// Returns the next press's crossing: the monitor's next refresh after it.
  impl::Microseconds NextCrossing() {
    const double frames =
        std::ceil(static_cast<double>(press_us_) / kMonitorPeriodUs);
    press_us_ += kTransitionGapUs;
    return impl::Microseconds{
        static_cast<uint64_t>(std::llround(frames * kMonitorPeriodUs))};
  }

 private:
  /// When the next key is pressed, on the device clock.
  uint64_t press_us_{5'000'000};
};

/// The same run with a static model, one its timed passes don't move.
class RefreshModelStaticFixture : public RefreshModelFixture {
 protected:
  RefreshModelStaticFixture() : RefreshModelFixture(/*adapt=*/false) {}
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_TEST_REFRESH_TEST_MODEL_MODEL_FIXTURE_H_
