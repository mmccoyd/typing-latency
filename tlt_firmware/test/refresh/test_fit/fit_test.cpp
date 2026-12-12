// Tests of FitCrossings, the monitor refresh period fit
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "refresh/crossing_window.h"

#include <gtest/gtest.h>

#include <cmath>
#include <vector>

#include "data_types.h"

namespace typing_latency_tester {

namespace {

/// Seed period for a 100 Hz selection.
constexpr impl::MicrosecondsF kSeed100Hz{1'000'000.0 / 100.0};
/// Seed period for a 60 Hz selection.
constexpr impl::MicrosecondsF kSeed60Hz{1'000'000.0 / 60.0};

/// Builds crossings on an exact lattice, one per transition.
///
/// `frame_gap` is how many frames pass between transitions, standing in
/// for the settle and report time between them. Alternating the gap by
/// one keeps the frame counts from being a plain arithmetic sequence,
/// which is what a real run's variable sampling produces.
std::vector<impl::Microseconds> CrossingsOn(double period_us, size_t count,
                                            int frame_gap) {
  std::vector<impl::Microseconds> crossings;
  crossings.reserve(count);
  int frame = 0;
  for (size_t i = 0; i < count; ++i) {
    crossings.emplace_back(std::llround(5'000'000.0 + frame * period_us));
    frame += frame_gap + static_cast<int>(i % 2);
  }
  return crossings;
}

/// Fits with the seed for the lattice's selection.
std::optional<RefreshFit> Fit(const std::vector<impl::Microseconds>& crossings,
                              impl::MicrosecondsF seed) {
  return FitCrossings(crossings.data(), crossings.size(), seed);
}

}  // namespace

/// Test: An exact lattice recovers its period, well under a microsecond.
TEST(RefreshFitExact, RecoversPeriodFromCleanLattice) {
  // True period a little off the selected 100 Hz, as a real monitor is
  const auto fit =
      Fit(CrossingsOn(10'000.15, kMaxFitCrossings, 47), kSeed100Hz);

  ASSERT_TRUE(fit);
  EXPECT_NEAR(fit->period.count(), 10'000.15, 0.01);
  EXPECT_EQ(fit->used, kMaxFitCrossings);
  // Rounding crossings to whole microseconds is the only scatter here
  EXPECT_LT(fit->resid_rms.count(), 1.0);
  // 33 transitions about 47 frames apart
  EXPECT_GT(fit->frames, 1'500u);
}

/// Test: A keystroke landing a frame late is absorbed by the frame count.
TEST(RefreshFitMissedFrames, FrameSlipsDoNotBreakTheFit) {
  auto crossings = CrossingsOn(10'000.15, kMaxFitCrossings, 47);
  crossings[5] += impl::Microseconds{10'000};
  crossings[12] += impl::Microseconds{10'000};
  crossings[23] += impl::Microseconds{20'000};

  const auto fit = Fit(crossings, kSeed100Hz);

  ASSERT_TRUE(fit);
  EXPECT_NEAR(fit->period.count(), 10'000.15, 0.01);
  EXPECT_LT(fit->resid_rms.count(), 1.0);
}

/// Test: Scatter about the lattice shows up in the grades, not the period.
TEST(RefreshFitJitter, JitterRaisesTheGradesOnly) {
  auto crossings = CrossingsOn(10'000.15, kMaxFitCrossings, 47);
  for (size_t i = 0; i < crossings.size(); ++i) {
    crossings[i] += impl::Microseconds{(i % 2 == 0) ? 200 : 0};
  }

  const auto fit = Fit(crossings, kSeed100Hz);

  ASSERT_TRUE(fit);
  EXPECT_NEAR(fit->period.count(), 10'000.15, 0.5);
  EXPECT_EQ(fit->used, kMaxFitCrossings);
  EXPECT_GT(fit->resid_rms.count(), 50.0);
  EXPECT_GT(fit->period_se.count(), 0.0);
}

/// Test: Crossings with no lattice near the seed give no fit.
TEST(RefreshFitWrongRate, UnrelatedTimingGivesNoFit) {
  // Gaps whose sub-frame part walks pseudo-randomly
  std::vector<impl::Microseconds> crossings;
  uint64_t at = 21'000;
  for (size_t i = 0; i < kMaxFitCrossings; ++i) {
    crossings.emplace_back(at);
    at += 470'000 + (i * 7'919) % 10'000;
  }

  EXPECT_FALSE(Fit(crossings, kSeed100Hz));
}

/// Test: Too few crossings to fit gives no fit rather than a guess.
TEST(RefreshFitGuards, TooFewCrossingsGiveNoFit) {
  const auto crossings = CrossingsOn(10'000.15, kMinFitCrossings - 1, 47);

  EXPECT_FALSE(Fit(crossings, kSeed100Hz));
}

/// Test: More crossings than the fit holds gives no fit, not an overrun.
TEST(RefreshFitGuards, TooManyCrossingsGiveNoFit) {
  const auto crossings = CrossingsOn(10'000.15, kMaxFitCrossings + 1, 47);

  EXPECT_FALSE(Fit(crossings, kSeed100Hz));
}

/// Test: Every crossing on one frame leaves no lever arm.
TEST(RefreshFitGuards, NoLeverArmGivesNoFit) {
  const std::vector<impl::Microseconds> crossings{
      impl::Microseconds{21'000}, impl::Microseconds{21'010},
      impl::Microseconds{21'020}, impl::Microseconds{21'030},
      impl::Microseconds{21'040}, impl::Microseconds{21'050}};

  EXPECT_FALSE(Fit(crossings, kSeed100Hz));
}

/// Test: An unusable seed or no crossings give no fit.
TEST(RefreshFitGuards, BadInputGivesNoFit) {
  const auto crossings = CrossingsOn(10'000.15, kMaxFitCrossings, 47);

  EXPECT_FALSE(Fit(crossings, impl::MicrosecondsF{0.0}));
  EXPECT_FALSE(FitCrossings(nullptr, crossings.size(), kSeed100Hz));
}

/// Test: A monitor's real rate near its 60 Hz label recovers from that seed.
TEST(RefreshFitSeedRange, RoundedModeRecoversFromLabel) {
  const auto fit =
      Fit(CrossingsOn(1'000'000.0 / 59.972, kMaxFitCrossings, 31), kSeed60Hz);

  ASSERT_TRUE(fit);
  EXPECT_NEAR(fit->period.count(), 1'000'000.0 / 59.972, 0.02);
  EXPECT_LT(fit->resid_rms.count(), 1.0);
}

/// Test: A 59.94 Hz monitor with 60 Hz selected still fits.
TEST(RefreshFitSeedRange, NtscRateRecoversFromSixtyHertzSeed) {
  const auto fit =
      Fit(CrossingsOn(1'000'000.0 / 59.94, kMaxFitCrossings, 31), kSeed60Hz);

  ASSERT_TRUE(fit);
  EXPECT_NEAR(fit->period.count(), 1'000'000.0 / 59.94, 0.02);
  EXPECT_EQ(fit->used, kMaxFitCrossings);
  EXPECT_LT(fit->resid_rms.count(), 1.0);
}

/// Test: A crossing half a frame off the lattice is skipped, not counted.
TEST(RefreshFitBadCrossings, OffLatticeCrossingIsSkipped) {
  auto crossings = CrossingsOn(10'000.15, kMaxFitCrossings, 47);
  crossings[10] += impl::Microseconds{5'000};

  const auto fit = Fit(crossings, kSeed100Hz);

  ASSERT_TRUE(fit);
  EXPECT_EQ(fit->used, kMaxFitCrossings - 1);
  EXPECT_NEAR(fit->period.count(), 10'000.15, 0.01);
  EXPECT_LT(fit->resid_rms.count(), 1.0);
}

/// Test: A whole pass early, rounding cleanly, stays out at any pass of four.
TEST(RefreshFitBadCrossings, WholeBadPassIsLeftOut) {
  // The shape of the run at pass 3: the sync's set and three timed passes
  constexpr size_t kPassSize = 3;
  constexpr size_t kSets = 4;
  const double period_us = 1'000'000.0 / 59.972;

  for (size_t bad_set = 0; bad_set < kSets; ++bad_set) {
    auto crossings = CrossingsOn(period_us, kPassSize * kSets, 31);
    for (size_t i = 0; i < kPassSize; ++i) {
      crossings[bad_set * kPassSize + i] -= impl::Microseconds{4'000};
    }

    const auto fit = Fit(crossings, kSeed60Hz);

    ASSERT_TRUE(fit) << "bad set " << bad_set;
    EXPECT_EQ(fit->used, kPassSize * (kSets - 1)) << "bad set " << bad_set;
    EXPECT_NEAR(fit->period.count(), period_us, 0.02) << "bad set " << bad_set;
    EXPECT_LT(fit->resid_rms.count(), 1.0) << "bad set " << bad_set;
  }
}

/// Test: A first crossing far off skips the rest, giving no fit, not a bad one.
TEST(RefreshFitBadCrossings, BadRootGivesNoFit) {
  auto crossings = CrossingsOn(10'000.15, kMaxFitCrossings, 47);
  crossings[0] -= impl::Microseconds{4'000};

  EXPECT_FALSE(Fit(crossings, kSeed100Hz));
}

/// Test: The line's end sits on the latest crossing of a clean lattice.
TEST(RefreshFitLineEnd, SitsOnTheLatestCrossing) {
  const auto crossings =
      CrossingsOn(1'000'000.0 / 59.972, kMaxFitCrossings, 31);

  const auto fit = Fit(crossings, kSeed60Hz);

  ASSERT_TRUE(fit);
  const double off_us =
      static_cast<double>(fit->line_end.count()) -
      static_cast<double>(crossings.back().count());
  EXPECT_NEAR(off_us, 0.0, 2.0);
}

/// Test: With the latest pass bad, the line's end stays on the true lattice.
TEST(RefreshFitLineEnd, StaysOnTheLatticeThroughABadLastPass) {
  const double period_us = 1'000'000.0 / 59.972;
  auto crossings = CrossingsOn(period_us, 12, 31);
  const auto last_good = crossings[8];
  for (size_t i = 9; i < 12; ++i) {
    crossings[i] -= impl::Microseconds{4'000};
  }

  const auto fit = Fit(crossings, kSeed60Hz);

  ASSERT_TRUE(fit);
  const double off_us = static_cast<double>(fit->line_end.count()) -
                        static_cast<double>(last_good.count());
  EXPECT_NEAR(off_us, 0.0, 2.0);
}

/// Test: A window not yet full holds and fits all its crossings.
TEST(CrossingWindowFill, HoldsAllUntilFull) {
  CrossingWindow window;
  for (const auto cross_at : CrossingsOn(10'000.15, kMaxFitCrossings - 1, 47)) {
    window.Note(cross_at);
  }

  EXPECT_EQ(window.count(), kMaxFitCrossings - 1);
  const auto fit = window.Fit(kSeed100Hz);
  ASSERT_TRUE(fit);
  EXPECT_EQ(fit->used, kMaxFitCrossings - 1);
}

/// Test: A long run, far past the window, still fits from a full window.
TEST(CrossingWindowFill, LongRunStaysAtTheWindow) {
  CrossingWindow window;
  for (const auto cross_at : CrossingsOn(1'000'000.0 / 59.94, 204, 31)) {
    window.Note(cross_at);
  }

  EXPECT_EQ(window.count(), kMaxFitCrossings);
  const auto fit = window.Fit(kSeed60Hz);
  ASSERT_TRUE(fit);
  EXPECT_EQ(fit->used, kMaxFitCrossings);
  EXPECT_NEAR(fit->period.count(), 1'000'000.0 / 59.94, 0.02);
}

/// Test: A full window fits only its latest crossings, following a change.
TEST(CrossingWindowFill, FollowsTheLatestCrossings) {
  // A stretch at one period, then a full window's worth at another
  CrossingWindow window;
  const auto older = CrossingsOn(10'000.15, 20, 47);
  for (const auto cross_at : older) {
    window.Note(cross_at);
  }
  for (const auto cross_at : CrossingsOn(10'000.60, kMaxFitCrossings, 47)) {
    window.Note(older.back() + 470'000_us + cross_at);
  }

  const auto fit = window.Fit(kSeed100Hz);

  ASSERT_TRUE(fit);
  EXPECT_NEAR(fit->period.count(), 10'000.60, 0.01);
}

}  // namespace typing_latency_tester
