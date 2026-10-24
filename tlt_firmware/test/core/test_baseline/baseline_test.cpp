// Test Baseline's goal and relations from given ranges, in the
// sub-samples' unit: the padding into the gap, its floor, and both
// directions
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "baseline.h"

#include <gtest/gtest.h>

#include "data_types.h"
#include "util/ms_window.h"
#include "util/util.h"

using typing_latency_tester::Baseline;
using typing_latency_tester::Brightness;
using typing_latency_tester::CleanedBright;
using typing_latency_tester::CodesFromSubSample;
using typing_latency_tester::Direction;
using typing_latency_tester::MinMax;
using typing_latency_tester::SubSampleFromCodes;

namespace {
/// A range given in codes, as the sub-samples' unit
MinMax Codes(int32_t min, int32_t max) {
  return {SubSampleFromCodes(Brightness(min)),
          SubSampleFromCodes(Brightness(max))};
}
}  // namespace

/// Test: Rising, the goal sits a third of the gap below B's minimum.
TEST(BaselineGoal, RisingPadsBelowBMin) {
  // A 100 to 110, B 200 to 220: a gap of 90 codes, a third of it 30
  const Baseline baseline(Codes(100, 110), Codes(200, 220));

  EXPECT_EQ(baseline.direction_, Direction::kIncrease);
  EXPECT_FALSE(baseline.overlap_);
  EXPECT_EQ(baseline.separation_, SubSampleFromCodes(Brightness(90)));
  EXPECT_EQ(baseline.BGoal(), SubSampleFromCodes(Brightness(170)));
}

/// Test: Falling, the goal sits a third of the gap above B's maximum.
TEST(BaselineGoal, FallingPadsAboveBMax) {
  const Baseline baseline(Codes(200, 220), Codes(100, 110));

  EXPECT_EQ(baseline.direction_, Direction::kDecrease);
  EXPECT_EQ(baseline.separation_, SubSampleFromCodes(Brightness(90)));
  EXPECT_EQ(baseline.BGoal(), SubSampleFromCodes(Brightness(140)));
}

/// Test: The padding is a third of the gap in the sub-samples' unit, so a
/// gap under a code still pads; only under three units does it floor to
/// zero and leave the goal on B's edge.
TEST(BaselineGoal, PaddingFloorsInSubSampleUnits) {
  // A gap of one code, 15 units, pads 5 units
  const Baseline one_code(Codes(100, 110), Codes(111, 120));
  EXPECT_EQ(one_code.separation_, SubSampleFromCodes(Brightness(1)));
  EXPECT_EQ(one_code.BGoal(),
            SubSampleFromCodes(Brightness(111)) - CleanedBright(5));

  // A gap of two units floors to no padding
  const MinMax a{CleanedBright(1500), CleanedBright(1650)};
  const MinMax b{CleanedBright(1652), CleanedBright(1800)};
  const Baseline two_units(a, b);
  EXPECT_EQ(two_units.separation_, CleanedBright(2));
  EXPECT_EQ(two_units.BGoal(), b.min);
}

/// Test: Overlapping ranges have no gap, so the goal sits on B's edge.
TEST(BaselineGoal, OverlapHasNoPadding) {
  const Baseline baseline(Codes(100, 150), Codes(140, 200));

  EXPECT_TRUE(baseline.overlap_);
  EXPECT_EQ(baseline.separation_, CleanedBright(0));
  EXPECT_EQ(baseline.BGoal(), SubSampleFromCodes(Brightness(140)));
}

/// Test: The wire gets the goal in whole codes, rounded half up, as the
/// ranges are, so it still sits between the rounded ranges.
TEST(BaselineGoal, WireRoundsToCodes) {
  // A gap of 10 codes pads 50 units, 3 codes and a third
  const Baseline baseline(Codes(100, 110), Codes(120, 130));

  EXPECT_EQ(baseline.BGoal(), SubSampleFromCodes(Brightness(120)) -
                                  CleanedBright(50));
  EXPECT_EQ(CodesFromSubSample(baseline.BGoal()), Brightness(117));
}
