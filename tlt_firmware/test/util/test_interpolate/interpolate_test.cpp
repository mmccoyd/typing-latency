// Test InterpolateCross: placing the goal between a straddling pair
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util/interpolate.h"

#include <gtest/gtest.h>

#include "data_types.h"

using typing_latency_tester::Brightness;
using typing_latency_tester::BrightnessAt;
using typing_latency_tester::CleanedBright;
using typing_latency_tester::InterpolateCross;

/// Test: A goal halfway up a rise lands halfway across the span
TEST(InterpolateCross, MidpointOnARise) {
  const BrightnessAt<Brightness> prior{7'225, Brightness{400}};
  const BrightnessAt<Brightness> at{7'275, Brightness{2000}};

  EXPECT_EQ(InterpolateCross(prior, at, Brightness{1200}), 7'250);
}

/// Test: A fall interpolates the same way, with the signs flipped
TEST(InterpolateCross, MidpointOnAFall) {
  const BrightnessAt<Brightness> prior{1'000, Brightness{2000}};
  const BrightnessAt<Brightness> at{1'050, Brightness{400}};

  EXPECT_EQ(InterpolateCross(prior, at, Brightness{1600}), 1'012);
}

/// Test: A pair before the reference, with negative times, still places
TEST(InterpolateCross, NegativeTimes) {
  const BrightnessAt<Brightness> prior{-475, Brightness{0}};
  const BrightnessAt<Brightness> at{-425, Brightness{100}};

  EXPECT_EQ(InterpolateCross(prior, at, Brightness{50}), -450);
}

/// Test: A target outside the pair's span clamps to an end
TEST(InterpolateCross, TargetOutsideSpanClamps) {
  const BrightnessAt<Brightness> prior{0, Brightness{100}};
  const BrightnessAt<Brightness> at{50, Brightness{200}};

  EXPECT_EQ(InterpolateCross(prior, at, Brightness{50}), 0);
  EXPECT_EQ(InterpolateCross(prior, at, Brightness{900}), 50);
}

/// Test: No brightness change across the pair returns the at time
TEST(InterpolateCross, NoChangeReturnsAt) {
  const BrightnessAt<Brightness> prior{0, Brightness{100}};
  const BrightnessAt<Brightness> at{50, Brightness{100}};

  EXPECT_EQ(InterpolateCross(prior, at, Brightness{100}), 50);
}

/// Test: A sub-code pair places the same way in its finer unit: a prior a
/// quarter of the way to the goal, in fifteenths of a code
TEST(InterpolateCross, CleanedBrightPlacesInItsUnit) {
  const BrightnessAt<CleanedBright> prior{7'225, CleanedBright{14'000}};
  const BrightnessAt<CleanedBright> at{7'275, CleanedBright{30'000}};

  EXPECT_EQ(InterpolateCross(prior, at, CleanedBright{18'000}), 7'237);
}
