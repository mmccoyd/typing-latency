// Tests of what a RefreshModel reports as passes end: the final period, its
// source, and the period offered to the next run
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <cstddef>

#include "data_types.h"
#include "model_fixture.h"
#include "refresh/fit.h"
#include "refresh/model.h"

namespace typing_latency_tester {

namespace {

/// How close a fit of whole-microsecond crossings lands on the monitor.
constexpr double kFitToleranceUs = 0.01;

/// The pass whose end first holds `kMinAdoptCrossings`: the sync's set, the
/// passes before it, and its own, numbered from zero.
constexpr size_t kAdoptingPass = kMinAdoptCrossings / kSubs - 2;

/// Scattered passes to feed after adopting, so the good crossings are no
/// longer a majority of the window.
constexpr size_t kScatteredPasses = kMinAdoptCrossings / kSubs;

}  // namespace

/// Test: the final period and source are the pass's presses used, so they
/// follow an adoption one pass late, together.
TEST_F(RefreshModelFixture, FinalPeriodLagsAdoptionByAPass) {
  Sync();
  for (size_t pass = 0; pass < kAdoptingPass; ++pass) {
    Pass(pass);
    ASSERT_EQ(model.FinalPeriodSource(), PeriodSource::kSelected)
        << "adopted before the window held enough crossings, at pass " << pass;
  }

  // The adopting pass: its presses used the start period, the lattice is
  // already on the fit, and the fit is offered to the next run
  Pass(kAdoptingPass);
  EXPECT_EQ(model.FinalPeriodSource(), PeriodSource::kSelected)
      << "the source moved in the same pass end that adopted";
  EXPECT_DOUBLE_EQ(model.FinalPeriod().count(), kSelected100Hz.count())
      << "the final period moved in the same pass end that adopted";
  EXPECT_NEAR(model.Lattice().Period().count(), kMonitorPeriodUs,
              kFitToleranceUs);
  ASSERT_TRUE(model.FittedPeriod());
  EXPECT_NEAR(model.FittedPeriod()->count(), kMonitorPeriodUs, kFitToleranceUs);

  // The next pass's presses used the fit
  Pass(kAdoptingPass + 1);
  EXPECT_NEAR(model.FinalPeriod().count(), kMonitorPeriodUs, kFitToleranceUs);
  EXPECT_EQ(model.FinalPeriodSource(), PeriodSource::kFit);
}

/// Test: once adopted, the source and lattice stay on the fit through passes
/// whose fit isn't adoptable, but the period offered to the next run doesn't.
TEST_F(RefreshModelFixture, SourceSticksButTheOfferDoesNot) {
  Sync();
  // Through the pass after adoption, the first whose presses used the fit
  for (size_t pass = 0; pass <= kAdoptingPass + 1; ++pass) {
    Pass(pass);
  }
  ASSERT_EQ(model.FinalPeriodSource(), PeriodSource::kFit);
  ASSERT_TRUE(model.FittedPeriod());
  const auto adopted_period = model.Lattice().Period();

  // Enough scattered passes that the good crossings are no longer a majority
  for (size_t i = 0; i < kScatteredPasses; ++i) {
    ScatteredPass(kAdoptingPass + 2 + i);
  }

  EXPECT_EQ(model.FinalPeriodSource(), PeriodSource::kFit)
      << "a pass without an adoptable fit changed the source";
  EXPECT_DOUBLE_EQ(model.Lattice().Period().count(), adopted_period.count())
      << "a pass without an adoptable fit moved the lattice";
  EXPECT_NEAR(model.FinalPeriod().count(), adopted_period.count(),
              kFitToleranceUs);
  EXPECT_FALSE(model.FittedPeriod())
      << "a period was offered to the next run from a pass that didn't adopt";
}

/// Test: a run too short to adopt reports its start period as final.
TEST_F(RefreshModelFixture, NeverAdoptedKeepsTheStart) {
  Sync();
  for (size_t pass = 0; pass < kAdoptingPass; ++pass) {
    Pass(pass);
  }

  EXPECT_EQ(model.FinalPeriodSource(), PeriodSource::kSelected);
  EXPECT_DOUBLE_EQ(model.FinalPeriod().count(), kSelected100Hz.count());
  EXPECT_DOUBLE_EQ(model.Lattice().Period().count(), kSelected100Hz.count());
  EXPECT_FALSE(model.FittedPeriod()) << "a run that never adopted offered one";
  ASSERT_TRUE(model.Fit()) << "the fit of too few crossings is not reported";
  EXPECT_FALSE(model.Fit()->IsAdoptable(kSelected100Hz));
}

/// Test: a static model keeps its synced lattice through passes that would
/// adopt, offers no period, and reports the fit all the same.
TEST_F(RefreshModelStaticFixture, KeepsTheLatticeAndReportsTheFit) {
  Sync();
  const auto synced_start = model.Lattice().StartTime();
  for (size_t pass = 0; pass <= kAdoptingPass + 1; ++pass) {
    Pass(pass);
  }

  EXPECT_EQ(model.Lattice().StartTime().count(), synced_start.count())
      << "a pass end moved a static model's start";
  EXPECT_DOUBLE_EQ(model.Lattice().Period().count(), kSelected100Hz.count());
  EXPECT_DOUBLE_EQ(model.FinalPeriod().count(), kSelected100Hz.count());
  EXPECT_EQ(model.FinalPeriodSource(), PeriodSource::kSelected);
  EXPECT_FALSE(model.FittedPeriod())
      << "a static model offered a period to the next run";
  ASSERT_TRUE(model.Fit()) << "a static model does not report the fit";
  EXPECT_TRUE(model.Fit()->IsAdoptable(kSelected100Hz));
  EXPECT_NEAR(model.Fit()->period.count(), kMonitorPeriodUs, kFitToleranceUs);
}

}  // namespace typing_latency_tester
