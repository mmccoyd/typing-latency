// Test InterpolateCross: placing the goal between a straddling pair.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sample/interpolate.h"

#include <gtest/gtest.h>

#include "data_types.h"

using typing_latency_tester::BrightnessAt;
using typing_latency_tester::CleanedBright;
using typing_latency_tester::InterpolateCross;
using typing_latency_tester::RawBright;
using typing_latency_tester::impl::OffsetUs;

/// Test: A goal halfway up a rise lands halfway across the span.
TEST(InterpolateCross, MidpointOnARise) {
  const BrightnessAt<RawBright> prior{OffsetUs{7'225}, RawBright{400}};
  const BrightnessAt<RawBright> at{OffsetUs{7'275}, RawBright{2000}};

  EXPECT_EQ(InterpolateCross(prior, at, RawBright{1200}), OffsetUs{7'250});
}

/// Test: A fall interpolates the same way, with the signs flipped.
TEST(InterpolateCross, MidpointOnAFall) {
  const BrightnessAt<RawBright> prior{OffsetUs{1'000}, RawBright{2000}};
  const BrightnessAt<RawBright> at{OffsetUs{1'050}, RawBright{400}};

  EXPECT_EQ(InterpolateCross(prior, at, RawBright{1600}), OffsetUs{1'012});
}

/// Test: A pair before the reference, with negative times, still places.
TEST(InterpolateCross, NegativeTimes) {
  const BrightnessAt<RawBright> prior{OffsetUs{-475}, RawBright{0}};
  const BrightnessAt<RawBright> at{OffsetUs{-425}, RawBright{100}};

  EXPECT_EQ(InterpolateCross(prior, at, RawBright{50}), OffsetUs{-450});
}

/// Test: A target outside the pair's span clamps to an end.
TEST(InterpolateCross, TargetOutsideSpanClamps) {
  const BrightnessAt<RawBright> prior{OffsetUs{0}, RawBright{100}};
  const BrightnessAt<RawBright> at{OffsetUs{50}, RawBright{200}};

  EXPECT_EQ(InterpolateCross(prior, at, RawBright{50}), OffsetUs{0});
  EXPECT_EQ(InterpolateCross(prior, at, RawBright{900}), OffsetUs{50});
}

/// Test: No brightness change across the pair returns the at time.
TEST(InterpolateCross, NoChangeReturnsAt) {
  const BrightnessAt<RawBright> prior{OffsetUs{0}, RawBright{100}};
  const BrightnessAt<RawBright> at{OffsetUs{50}, RawBright{100}};

  EXPECT_EQ(InterpolateCross(prior, at, RawBright{100}), OffsetUs{50});
}

/// Test: A sub-code pair places the same way in its finer unit.
///
/// The prior is a quarter of the way to the goal, in fifteenths of a code.
TEST(InterpolateCross, CleanedBrightPlacesInItsUnit) {
  const BrightnessAt<CleanedBright> prior{OffsetUs{7'225},
                                          CleanedBright{14'000}};
  const BrightnessAt<CleanedBright> at{OffsetUs{7'275}, CleanedBright{30'000}};

  EXPECT_EQ(InterpolateCross(prior, at, CleanedBright{18'000}),
            OffsetUs{7'237});
}
