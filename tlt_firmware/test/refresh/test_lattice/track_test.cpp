// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "data_types.h"
#include "lattice_fixture.h"
#include "refresh/lattice.h"

using typing_latency_tester::kLatticeTrackGain;
using typing_latency_tester::Lattice100HzFixture;
using typing_latency_tester::RefreshLattice;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::MicrosecondsF;

/// Test: A tight set moves the start by the gain times its mean residual
TEST_F(Lattice100HzFixture, TightSetMovesByGainOfMean) {
  // Crossings 500, 600, and 700 us into three successive frames: mean 600
  lattice.NoteCrossing(Microseconds(3'500));
  lattice.NoteCrossing(Microseconds(13'600));
  lattice.NoteCrossing(Microseconds(23'700));

  const auto moved = lattice.EndPass();
  ASSERT_TRUE(moved.has_value()) << "a tight set did not move the start";
  EXPECT_NEAR(moved->count(), 600.0 * kLatticeTrackGain, tolerance_us)
      << "move is not the gain times the mean residual";
  // The start holds whole microseconds, so it's within half of one
  EXPECT_NEAR(static_cast<double>(lattice.StartTime().count()),
              3'000.0 + 600.0 * kLatticeTrackGain, 0.5)
      << "start did not move by the returned amount";
}

/// Test: A set late in the frame reads negative and moves the start back
TEST_F(Lattice100HzFixture, NegativeMeanMovesBack) {
  // Crossings 400 and 500 us before the next start: mean -450
  lattice.NoteCrossing(Microseconds(12'600));
  lattice.NoteCrossing(Microseconds(22'500));

  const auto moved = lattice.EndPass();
  ASSERT_TRUE(moved.has_value()) << "a tight late set did not move the start";
  EXPECT_NEAR(moved->count(), -450.0 * kLatticeTrackGain, tolerance_us)
      << "move is not the gain times the negative mean residual";
  // The start holds whole microseconds, so it's within half of one
  EXPECT_NEAR(static_cast<double>(lattice.StartTime().count()),
              3'000.0 - 450.0 * kLatticeTrackGain, 0.5)
      << "start did not move back by the returned amount";
}

/// Test: One crossing can't vouch for itself, so it doesn't move the start
TEST_F(Lattice100HzFixture, SingleCrossingNoMove) {
  lattice.NoteCrossing(Microseconds(3'600));

  EXPECT_FALSE(lattice.EndPass().has_value())
      << "a single crossing moved the start";
  EXPECT_EQ(lattice.StartTime().count(), 3'000u);
}

/// Test: A set spread wider than the limit is distrusted and doesn't move
TEST_F(Lattice100HzFixture, WideSpreadNoMove) {
  // A wrong Hz scatters crossings across the frame: 1,000 and 4,000 us in
  lattice.NoteCrossing(Microseconds(4'000));
  lattice.NoteCrossing(Microseconds(17'000));

  EXPECT_FALSE(lattice.EndPass().has_value())
      << "a widely spread set moved the start";
  EXPECT_EQ(lattice.StartTime().count(), 3'000u);
}

/// Test: A set straddling the half-frame mark disagrees in sign and is wide
TEST_F(Lattice100HzFixture, HalfFrameStraddleNoMove) {
  // 4,900 us in reads +4,900; 5,100 us in folds to -4,900
  lattice.NoteCrossing(Microseconds(7'900));
  lattice.NoteCrossing(Microseconds(18'100));

  EXPECT_FALSE(lattice.EndPass().has_value())
      << "a set straddling the half frame moved the start";
}

/// Test: EndPass clears the set, so the next pass is judged on its own
TEST_F(Lattice100HzFixture, EndPassClearsSet) {
  // A full pass, then one crossing in the next pass
  lattice.NoteCrossing(Microseconds(3'500));
  lattice.NoteCrossing(Microseconds(13'500));
  std::ignore = lattice.EndPass();
  lattice.NoteCrossing(Microseconds(23'600));

  EXPECT_FALSE(lattice.EndPass().has_value())
      << "a lone crossing in the second pass counted the first pass's set";
}

/// Test: With tracking off, crossings are noted but never move the start
TEST(LatticeTrack, TrackingOffNeverMoves) {
  RefreshLattice lattice{MicrosecondsF{10'000.0}, /*track=*/false};
  lattice.SetStart(Microseconds(3'000));

  // The same tight set that moves a tracking lattice
  lattice.NoteCrossing(Microseconds(3'500));
  lattice.NoteCrossing(Microseconds(13'600));
  lattice.NoteCrossing(Microseconds(23'700));

  EXPECT_FALSE(lattice.EndPass().has_value())
      << "a non-tracking lattice moved its start";
  EXPECT_EQ(lattice.StartTime().count(), 3'000u);
}
