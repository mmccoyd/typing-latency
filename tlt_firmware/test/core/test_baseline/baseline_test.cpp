// Test Baseline's goal and relations from given ranges.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// In the subsamples' unit: the padding into the gap, its floor, both
// directions, and the goal failures that stop a run.

#include "baseline.h"

#include <gtest/gtest.h>

#include <optional>

#include "data_types.h"
#include "sample/ms_window.h"
#include "sample/util.h"

using typing_latency_tester::Baseline;
using typing_latency_tester::CleanedBright;
using typing_latency_tester::CodesFromSubSample;
using typing_latency_tester::Direction;
using typing_latency_tester::GoalFail;
using typing_latency_tester::MinMax;
using typing_latency_tester::RawBright;
using typing_latency_tester::ReadsError;
using typing_latency_tester::SubSampleFromCodes;

namespace {
/// Returns a range given in codes, as the subsamples' unit.
MinMax Codes(int32_t min, int32_t max) {
  return {SubSampleFromCodes(RawBright(min)),
          SubSampleFromCodes(RawBright(max))};
}
}  // namespace

/// Test: Rising, the goal sits a third of the gap below B's minimum.
TEST(BaselineGoal, RisingPadsBelowBMin) {
  // A 100 to 110, B 200 to 220: a gap of 90 codes, a third of it 30
  const Baseline baseline(Codes(100, 110), Codes(200, 220));

  EXPECT_EQ(baseline.direction(), Direction::kIncrease);
  EXPECT_FALSE(baseline.overlap());
  EXPECT_EQ(baseline.separation(), SubSampleFromCodes(RawBright(90)));
  EXPECT_EQ(baseline.BGoal(), SubSampleFromCodes(RawBright(170)));
  EXPECT_FALSE(baseline.goal_fail().has_value());
}

/// Test: Falling, the goal sits a third of the gap above B's maximum.
TEST(BaselineGoal, FallingPadsAboveBMax) {
  const Baseline baseline(Codes(200, 220), Codes(100, 110));

  EXPECT_EQ(baseline.direction(), Direction::kDecrease);
  EXPECT_EQ(baseline.separation(), SubSampleFromCodes(RawBright(90)));
  EXPECT_EQ(baseline.BGoal(), SubSampleFromCodes(RawBright(140)));
}

/// Test: The padding is a third of the gap in the subsamples' unit.
///
/// A gap under a code still pads;
/// only under three units does it floor to zero
/// and leave the goal on B's edge.
TEST(BaselineGoal, PaddingFloorsInSubSampleUnits) {
  // A gap of one code, 15 units, pads 5 units
  const Baseline one_code(Codes(100, 110), Codes(111, 120));
  EXPECT_EQ(one_code.separation(), SubSampleFromCodes(RawBright(1)));
  EXPECT_EQ(one_code.BGoal(),
            SubSampleFromCodes(RawBright(111)) - CleanedBright(5));

  // A gap of two units floors to no padding.
  // A's top rounds down to 110 codes and B's bottom up to 111, so the
  // ranges are apart in whole codes and still place a goal.
  const MinMax a{CleanedBright(1500), CleanedBright(1657)};
  const MinMax b{CleanedBright(1659), CleanedBright(1800)};
  const Baseline two_units(a, b);
  EXPECT_FALSE(two_units.overlap());
  EXPECT_EQ(two_units.separation(), CleanedBright(2));
  EXPECT_EQ(two_units.BGoal(), b.min);
}

/// Test: Overlapping ranges have no gap, so no goal and low separation.
TEST(BaselineGoal, OverlapHasNoGoal) {
  const Baseline baseline(Codes(100, 150), Codes(140, 200));

  EXPECT_TRUE(baseline.overlap());
  EXPECT_EQ(baseline.separation(), CleanedBright(0));
  EXPECT_FALSE(baseline.BGoal().has_value());
  EXPECT_EQ(baseline.goal_fail(), GoalFail::kLowSeparation);
}

/// Test: Ranges that round onto the same code place no goal.
///
/// They're a fraction of a code apart,
/// and overlap as the wire sees them.
TEST(BaselineGoal, TouchingInCodesHasNoGoal) {
  // A's top, 110.67 codes, and B's bottom, 110.87, both round to 111
  const MinMax a{CleanedBright(1500), CleanedBright(1660)};
  const MinMax b{CleanedBright(1663), CleanedBright(1800)};
  const Baseline baseline(a, b);

  EXPECT_EQ(baseline.separation(), CleanedBright(3));
  EXPECT_TRUE(baseline.overlap());
  EXPECT_FALSE(baseline.BGoal().has_value());
  EXPECT_EQ(baseline.goal_fail(), GoalFail::kLowSeparation);
}

/// Test: Ranges apart by less than the run needs keep their goal.
///
/// They stop the run with low separation.
TEST(BaselineGoal, CloseKeepsGoalWithLowSeparation) {
  // A gap of 5 codes, under the 12 needed, pads 25 units
  const Baseline baseline(Codes(100, 110), Codes(115, 120));

  EXPECT_FALSE(baseline.overlap());
  EXPECT_EQ(baseline.BGoal(),
            SubSampleFromCodes(RawBright(115)) - CleanedBright(25));
  EXPECT_EQ(baseline.goal_fail(), GoalFail::kLowSeparation);
}

/// Test: A baseline with no brightness reports that sampling failed.
///
/// It has no range to place a goal against.
TEST(BaselineGoal, MissingRangeHasNoGoal) {
  const Baseline baseline(Codes(100, 110), std::nullopt, ReadsError::kStalled);

  EXPECT_FALSE(baseline.BGoal().has_value());
  EXPECT_EQ(baseline.goal_fail(), GoalFail::kSamplingFailed);
  EXPECT_EQ(baseline.bright_fail(), ReadsError::kStalled);
}

/// Test: A short baseline whose ranges formed and are apart keeps its goal.
///
/// It stops the run, as sampling failed.
TEST(BaselineGoal, ShortWithRangesKeepsGoal) {
  const Baseline baseline(Codes(100, 110), Codes(200, 220),
                          ReadsError::kLapped);

  EXPECT_EQ(baseline.BGoal(), SubSampleFromCodes(RawBright(170)));
  EXPECT_EQ(baseline.goal_fail(), GoalFail::kSamplingFailed);
}

/// Test: Ranges too close report low separation, even from a short baseline.
///
/// The ranges formed,
/// and no more reads would have let the run time them.
TEST(BaselineGoal, CloseOutranksShort) {
  const Baseline baseline(Codes(100, 150), Codes(140, 200),
                          ReadsError::kOverflowed);

  EXPECT_EQ(baseline.goal_fail(), GoalFail::kLowSeparation);
  EXPECT_EQ(baseline.bright_fail(), ReadsError::kOverflowed);
}

/// Test: The wire gets the goal in whole codes, rounded half up.
///
/// The ranges round the same way,
/// so the goal still sits between the rounded ranges.
TEST(BaselineGoal, WireRoundsToCodes) {
  // A gap of 10 codes pads 50 units, 3 codes and a third
  const Baseline baseline(Codes(100, 110), Codes(120, 130));

  EXPECT_EQ(baseline.BGoal(),
            SubSampleFromCodes(RawBright(120)) - CleanedBright(50));
  ASSERT_TRUE(baseline.BGoal().has_value());
  EXPECT_EQ(CodesFromSubSample(*baseline.BGoal()), RawBright(117));
}
