// Tests of adopting a refresh period fit onto the lattice
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <tuple>

#include "data_types.h"
#include "refresh/crossing_window.h"
#include "refresh/fit.h"
#include "refresh/lattice.h"

namespace typing_latency_tester {

namespace {

constexpr impl::MicrosecondsF kSeed60Hz{1'000'000.0 / 60.0};

/// Time between the transitions of a run, about what a real one takes.
constexpr uint64_t kTransitionGapUs = 520'000;
/// The monitor's real period, 480 ppm wide of the 60 Hz label.
const double kMonitorPeriodUs = 1'000'000.0 / 59.972;

/// A fit good enough to adopt, for tests to spoil one field of.
RefreshFit AdoptableFit() {
  RefreshFit fit;
  fit.period = impl::MicrosecondsF{1'000'000.0 / 59.972};
  fit.period_se = impl::MicrosecondsF{0.05};
  fit.used = kMinAdoptCrossings;
  return fit;
}

/// The crossing for a press: the next refresh of the monitor after it.
impl::Microseconds NextMonitorCrossing(uint64_t press_us) {
  const double frames =
      std::ceil(static_cast<double>(press_us) / kMonitorPeriodUs);
  return impl::Microseconds{
      static_cast<uint64_t>(std::llround(frames * kMonitorPeriodUs))};
}

/// Fit the window and offer the fit to the lattice, as a run's pass end does.
bool FitAndAdopt(RefreshLattice& lattice, const CrossingWindow& window,
                 impl::MicrosecondsF seed, impl::MicrosecondsF selected) {
  const auto fit = window.Fit(seed);
  return fit && AdoptFit(lattice, *fit, selected);
}

}  // namespace

/// Test: a fit with enough crossings, low noise, and in range is adoptable.
TEST(RefreshFitAdoptable, GoodFitIsAdoptable) {
  EXPECT_TRUE(AdoptableFit().IsAdoptable(kSeed60Hz));
}

/// Test: too few crossings aren't adoptable, however low the noise reads.
TEST(RefreshFitAdoptable, TooFewCrossingsAreNot) {
  auto fit = AdoptableFit();
  fit.used = kMinAdoptCrossings - 1;

  EXPECT_FALSE(fit.IsAdoptable(kSeed60Hz));
}

/// Test: a period with too much noise isn't adoptable.
TEST(RefreshFitAdoptable, NoisyPeriodIsNot) {
  auto fit = AdoptableFit();
  fit.period_se = fit.period * (kMaxAdoptSePpm * 1.1 / 1e6);

  EXPECT_FALSE(fit.IsAdoptable(kSeed60Hz));
}

/// Test: 59.94 Hz with 60 selected is in range, either side of the selection.
TEST(RefreshFitAdoptable, RangeSpansNtscConfusion) {
  auto fit = AdoptableFit();
  fit.period = impl::MicrosecondsF{1'000'000.0 / 59.94};
  EXPECT_TRUE(fit.IsAdoptable(kSeed60Hz));

  fit.period = impl::MicrosecondsF{1'000'000.0 / 60.06};
  EXPECT_TRUE(fit.IsAdoptable(kSeed60Hz));
}

/// Test: a period past the range, either side, means the wrong Hz is selected.
TEST(RefreshFitAdoptable, PastTheRangeIsNot) {
  auto fit = AdoptableFit();
  fit.period = kSeed60Hz * (1.0 + 1'600e-6);
  EXPECT_FALSE(fit.IsAdoptable(kSeed60Hz));

  fit.period = kSeed60Hz * (1.0 - 1'600e-6);
  EXPECT_FALSE(fit.IsAdoptable(kSeed60Hz));
}

/// Test: adopting replaces both the lattice's period and its start.
TEST(LatticeAdopt, ReplacesPeriodAndStart) {
  RefreshLattice lattice{kSeed60Hz};
  lattice.SetStart(impl::Microseconds{3'000});

  ASSERT_TRUE(lattice.Adopt(impl::MicrosecondsF{16'674.0},
                            impl::Microseconds{9'000'000}));

  EXPECT_DOUBLE_EQ(lattice.Period().count(), 16'674.0);
  EXPECT_EQ(lattice.StartTime().count(), 9'000'000u);
  EXPECT_NEAR(lattice.OffsetOfMicroF(impl::Microseconds{9'016'674}).count(),
              0.0, 1e-6);
}

/// Test: with tracking off, the lattice stays as selected.
TEST(LatticeAdopt, TrackingOffKeepsTheLattice) {
  RefreshLattice lattice{kSeed60Hz, false};
  lattice.SetStart(impl::Microseconds{3'000});

  EXPECT_FALSE(lattice.Adopt(impl::MicrosecondsF{16'674.0},
                             impl::Microseconds{9'000'000}));

  EXPECT_DOUBLE_EQ(lattice.Period().count(), kSeed60Hz.count());
  EXPECT_EQ(lattice.StartTime().count(), 3'000u);
}

/// Test: with tracking off, a good fit isn't reported as adopted.
TEST(AdoptFitDecision, TrackingOffReportsNotAdopted) {
  RefreshLattice lattice{kSeed60Hz, false};
  lattice.SetStart(impl::Microseconds{3'000});
  const RefreshFit fit = AdoptableFit();
  ASSERT_TRUE(fit.IsAdoptable(kSeed60Hz));

  EXPECT_FALSE(AdoptFit(lattice, fit, kSeed60Hz));

  EXPECT_DOUBLE_EQ(lattice.Period().count(), kSeed60Hz.count());
  EXPECT_EQ(lattice.StartTime().count(), 3'000u);
}

/// Test: the range stays around the selected period, not a carried seed.
TEST(AdoptFitDecision, JudgesAgainstSelectedNotSeed) {
  // A monitor past the range of 60 Hz, though near the seed carried in
  const double period_us = kSeed60Hz.count() * (1.0 + 1'600e-6);
  const impl::MicrosecondsF seed{kSeed60Hz.count() * (1.0 + 1'500e-6)};
  RefreshLattice lattice{seed};
  lattice.SetStart(impl::Microseconds{3'000});
  CrossingWindow window;
  for (size_t i = 0; i < kMaxFitCrossings; ++i) {
    window.Note(impl::Microseconds{static_cast<uint64_t>(
        std::llround(5'000'000.0 + static_cast<double>(i * 31) * period_us))});
  }

  EXPECT_FALSE(FitAndAdopt(lattice, window, seed, kSeed60Hz));
  EXPECT_DOUBLE_EQ(lattice.Period().count(), seed.count());
  EXPECT_TRUE(window.Fit(seed));
}

/// Test: a run starting from a carried period has no lag from its first pass.
TEST(AdoptFitDecision, CarriedPeriodStartsOnTheLattice) {
  constexpr size_t kPerPass = 3;
  constexpr size_t kPassesRun = 11;  // the sync's set and ten timed

  const impl::MicrosecondsF carried{kMonitorPeriodUs};
  RefreshLattice lattice{carried};
  CrossingWindow window;
  uint64_t press_us = 5'000'000;
  bool seeded = false;
  double worst_us = 0.0;

  for (size_t pass = 0; pass < kPassesRun; ++pass) {
    for (size_t sub = 0; sub < kPerPass; ++sub) {
      const auto cross_at = NextMonitorCrossing(press_us);
      if (!seeded) {
        lattice.SetStart(cross_at);
        seeded = true;
      }
      worst_us =
          std::max(worst_us, std::fabs(lattice.ResidualOf(cross_at).count()));
      lattice.NoteCrossing(cross_at);
      window.Note(cross_at);
      press_us += kTransitionGapUs;
    }

    // The same order as a run's pass end: the tracker, then the fit
    std::ignore = lattice.EndPass();
    std::ignore = FitAndAdopt(lattice, window, carried, kSeed60Hz);
  }

  EXPECT_LT(worst_us, 5.0);
}

/// Test: over a run, adoption takes crossings from lag onto the lattice.
TEST(AdoptFitDecision, ClosedLoopRemovesTheLag) {
  constexpr size_t kPerPass = 3;
  constexpr size_t kPassesRun = 11;  // the sync's set and ten timed
  constexpr double kTrackerLagUs = 700.0;

  RefreshLattice lattice{kSeed60Hz};
  CrossingWindow window;
  uint64_t press_us = 5'000'000;
  bool seeded = false;
  size_t first_adopted_pass = kPassesRun;
  double last_pass_worst_us = 0.0;
  double before_adopting_worst_us = 0.0;

  for (size_t pass = 0; pass < kPassesRun; ++pass) {
    double worst_us = 0.0;
    for (size_t sub = 0; sub < kPerPass; ++sub) {
      const auto cross_at = NextMonitorCrossing(press_us);
      if (!seeded) {
        lattice.SetStart(cross_at);
        seeded = true;
      }
      worst_us =
          std::max(worst_us, std::fabs(lattice.ResidualOf(cross_at).count()));
      lattice.NoteCrossing(cross_at);
      window.Note(cross_at);
      press_us += kTransitionGapUs;
    }
    if (first_adopted_pass == kPassesRun) {
      before_adopting_worst_us = worst_us;
    }
    last_pass_worst_us = worst_us;

    // The same order as a run's pass end: the tracker, then the fit
    std::ignore = lattice.EndPass();
    if (FitAndAdopt(lattice, window, kSeed60Hz, kSeed60Hz) &&
        first_adopted_pass == kPassesRun) {
      first_adopted_pass = pass;
    }
  }

  // Twelve crossings is the end of the fourth, the sync's set plus three
  EXPECT_EQ(first_adopted_pass, 3u);
  EXPECT_NEAR(lattice.Period().count(), kMonitorPeriodUs, 0.02);
  // The seed's period lags by about 480 ppm over each anchor's age...
  EXPECT_GT(before_adopting_worst_us, kTrackerLagUs);
  // ...and the fitted one leaves only rounding
  EXPECT_LT(last_pass_worst_us, 5.0);
}

}  // namespace typing_latency_tester
