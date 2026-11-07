// Tests of how a RefreshModel starts a run: its period, source, and sync
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <optional>

#include "data_types.h"
#include "model_fixture.h"
#include "refresh/model.h"

namespace typing_latency_tester {

/// Test: with no earlier fit, a run starts on the selected period.
TEST(RefreshModelStart, SelectedPeriodWithoutAnEarlierFit) {
  const RefreshModel model{kSelected100Hz, std::nullopt};

  EXPECT_DOUBLE_EQ(model.StartPeriod().count(), kSelected100Hz.count());
  EXPECT_DOUBLE_EQ(model.Lattice().Period().count(), kSelected100Hz.count());
  EXPECT_EQ(model.FinalPeriodSource(), PeriodSource::kSelected);
  EXPECT_FALSE(model.Fit()) << "a fresh model reports a fit";
  EXPECT_FALSE(model.FittedPeriod()) << "a fresh model offers a period";
}

/// Test: with an earlier fit, a run starts on it, and says so.
TEST(RefreshModelStart, EarlierFitPeriodWhenGiven) {
  const impl::MicrosecondsF earlier{kMonitorPeriodUs};
  const RefreshModel model{kSelected100Hz, earlier};

  EXPECT_DOUBLE_EQ(model.StartPeriod().count(), earlier.count());
  EXPECT_DOUBLE_EQ(model.Lattice().Period().count(), earlier.count());
  EXPECT_DOUBLE_EQ(model.SelectedPeriod().count(), kSelected100Hz.count())
      << "the selected period is not kept beside the earlier fit";
  EXPECT_EQ(model.FinalPeriodSource(), PeriodSource::kEarlierFit);
}

/// Test: the sync pass moves the phase onto its crossings, without a fit.
TEST_F(RefreshModelFixture, SyncMovesThePhaseAndFitsNothing) {
  // Seed at the first crossing, then note the rest, summing their residuals
  const auto first = NextCrossing();
  model.SeedStart(first);
  model.NoteCrossing(first);
  double residual_sum_us = 0.0;
  for (size_t sub = 1; sub < kSubs; ++sub) {
    const auto cross_at = NextCrossing();
    residual_sum_us += model.Lattice().ResidualOf(cross_at).count();
    model.NoteCrossing(cross_at);
  }
  model.EndSync();

  // The phase moved by the set's mean residual; the period is untouched
  const double expected_start_us =
      static_cast<double>(first.count()) + residual_sum_us / kSubs;
  EXPECT_NEAR(static_cast<double>(model.Lattice().StartTime().count()),
              expected_start_us, 1.0)
      << "the sync did not move the start by the mean residual";
  EXPECT_DOUBLE_EQ(model.Lattice().Period().count(), kSelected100Hz.count());
  EXPECT_FALSE(model.Fit()) << "the sync pass fitted a period";
  EXPECT_EQ(model.FinalPeriodSource(), PeriodSource::kSelected);
}

}  // namespace typing_latency_tester
