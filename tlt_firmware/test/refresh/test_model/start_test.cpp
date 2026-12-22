// Tests of how a RefreshModel starts a run: its period, source, and sync.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <optional>

#include "data_types.h"
#include "model_fixture.h"
#include "refresh/model.h"

namespace typing_latency_tester {

/// Test: With no earlier fit, a run starts on the selected period.
TEST(RefreshModelStart, SelectedPeriodWithoutAnEarlierFit) {
  const RefreshModel model{kSelected100Hz, std::nullopt, /*adapt=*/true};

  EXPECT_DOUBLE_EQ(model.start_period().count(), kSelected100Hz.count());
  EXPECT_DOUBLE_EQ(model.lattice().period().count(), kSelected100Hz.count());
  EXPECT_EQ(model.final_period_source(), PeriodSource::kSelected);
  EXPECT_FALSE(model.fit()) << "a fresh model reports a fit";
  EXPECT_FALSE(model.fitted_period()) << "a fresh model offers a period";
}

/// Test: With an earlier fit, a run starts on it, and says so.
TEST(RefreshModelStart, EarlierFitPeriodWhenGiven) {
  const impl::MicrosecondsF earlier{kMonitorPeriodUs};
  const RefreshModel model{kSelected100Hz, earlier, /*adapt=*/true};

  EXPECT_DOUBLE_EQ(model.start_period().count(), earlier.count());
  EXPECT_DOUBLE_EQ(model.lattice().period().count(), earlier.count());
  EXPECT_DOUBLE_EQ(model.selected_period().count(), kSelected100Hz.count())
      << "the selected period is not kept beside the earlier fit";
  EXPECT_EQ(model.final_period_source(), PeriodSource::kEarlierFit);
}

/// Test: The sync pass moves the phase onto its crossings, without a fit.
TEST_F(RefreshModelFixture, SyncMovesThePhaseAndFitsNothing) {
  // Seed at the first crossing, then note the rest, summing their residuals
  const auto first = NextCrossing();
  model.SeedStart(first);
  model.NoteCrossing(first);
  double residual_sum_us = 0.0;
  for (size_t sub = 1; sub < kSubs; ++sub) {
    const auto cross_at = NextCrossing();
    residual_sum_us += model.lattice().ResidualOf(cross_at).count();
    model.NoteCrossing(cross_at);
  }
  model.EndSync();

  // The phase moved by the set's mean residual; the period is untouched
  const double expected_start_us =
      static_cast<double>(first.count()) + residual_sum_us / kSubs;
  EXPECT_NEAR(static_cast<double>(model.lattice().start_time().count()),
              expected_start_us, 1.0)
      << "the sync did not move the start by the mean residual";
  EXPECT_DOUBLE_EQ(model.lattice().period().count(), kSelected100Hz.count());
  EXPECT_FALSE(model.fit()) << "the sync pass fitted a period";
  EXPECT_EQ(model.final_period_source(), PeriodSource::kSelected);
}

/// Test: A static model's sync moves the phase as an adapting model's does.
TEST_F(RefreshModelStaticFixture, SyncMovesThePhaseAsWhenAdapting) {
  // Feed both models the same sync pass
  RefreshModel adapting{kSelected100Hz, std::nullopt, /*adapt=*/true};
  const auto first = NextCrossing();
  model.SeedStart(first);
  adapting.SeedStart(first);
  model.NoteCrossing(first);
  adapting.NoteCrossing(first);
  for (size_t sub = 1; sub < kSubs; ++sub) {
    const auto cross_at = NextCrossing();
    model.NoteCrossing(cross_at);
    adapting.NoteCrossing(cross_at);
  }
  model.EndSync();
  adapting.EndSync();

  EXPECT_NE(model.lattice().start_time().count(), first.count())
      << "the sync left a static model on its seeded start";
  EXPECT_EQ(model.lattice().start_time().count(),
            adapting.lattice().start_time().count());
}

}  // namespace typing_latency_tester
