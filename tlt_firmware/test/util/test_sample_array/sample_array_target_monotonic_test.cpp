// Test SampleArray(board, ref, brightness_tgt, direction) on monotonic steps
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board_fake_scripted.h"
#include "data_types.h"
#include "util/sample_array.h"
#include "util/util.h"

using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::Brightness;
using typing_latency_tester::Direction;
using typing_latency_tester::SampleArrayLarge;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;

// Two-step rising edge: low for first 5 ms, then strictly above the target
class RisingStepFixture : public ::testing::Test {
 protected:
  RisingStepFixture() {
    board.SetBrightnessTimeline({
        {Microseconds(0), Brightness(50)},
        {Microseconds(5'000), Brightness(150)},
    });
  }

  BoardFakeScripted board{2};
};

TEST_F(RisingStepFixture, IncreaseLatchesAtFirstSatisfyingSample) {
  // Construct with target 100 and rising direction; reference at "now" = 0
  const auto arr =
      SampleArrayLarge(board, Microseconds(0), Brightness(100),
                       Direction::kIncrease);

  // First sample at or above target is index 5; the satisfy run starts there
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 5u);
  EXPECT_EQ(arr.latency_, Milliseconds(5));

  // Loop continues kSamplesExtra (40) past kSamplesNeedToSatisfy (10) after
  // the latch: 6 pre-latch + 1 latch + 40 extras + 9 tail = 56
  EXPECT_EQ(arr.samples_cnt_, 56u);

  // Spot-check that the recorded medians track the scripted timeline
  EXPECT_EQ(arr.samples_[0].Median(), Brightness(50));
  EXPECT_EQ(arr.samples_[5].Median(), Brightness(150));
}

// Same rising-step scenario but with a 15 ms reference (clean ms-boundary)
TEST(RisingStepShiftedReference, IncreaseWithReference15000) {
  // Timeline shifted forward to match the shifted reference; sample i still
  // sees brightness for absolute board time = 15000 + i ms
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(15'000), Brightness(50)},
      {Microseconds(20'000), Brightness(150)},
  });
  // Advance the fake clock so "now" == reference; sample 0's Time() is 0
  board.delayMicroseconds(Microseconds(15'000));

  const auto arr =
      SampleArrayLarge(board, Microseconds(15'000), Brightness(100),
                       Direction::kIncrease);

  // Behaves identically to the reference=0 case — Time() is reference-relative
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 5u);
  EXPECT_EQ(arr.latency_, Milliseconds(5));
  EXPECT_EQ(arr.samples_cnt_, 56u);
}

// Reference at sub-ms phase 200 us (3'200 = 3 ms + 200 us). The constructor
// captures elapsed = micros - reference as a uint32_t, so reference must be
// at or before "now" — otherwise the elapsed value wraps to a huge number
TEST(RisingStepShiftedReference, IncreaseWithReference3200) {
  // Timeline anchored at the reference, with the rising edge 5 ms later
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(3'200), Brightness(50)},
      {Microseconds(8'200), Brightness(150)},
  });
  // Pre-advance 700 us past reference so the constructor must add 300 us of
  // alignment delay to land on the next ms-from-reference boundary
  board.delayMicroseconds(Microseconds(3'900));

  const auto arr =
      SampleArrayLarge(board, Microseconds(3'200), Brightness(100),
                       Direction::kIncrease);

  // Sample 0's Time() is 1 ms (700 us already elapsed + 300 us alignment),
  // so the rising edge at +5 ms lands on sample 4
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 4u);
  EXPECT_EQ(arr.latency_, Milliseconds(5));
  EXPECT_EQ(arr.samples_cnt_, 55u);
}

// Two-step falling edge: high for first 4 ms, then strictly below the target
class FallingStepFixture : public ::testing::Test {
 protected:
  FallingStepFixture() {
    board.SetBrightnessTimeline({
        {Microseconds(0), Brightness(400)},
        {Microseconds(4'000), Brightness(180)},
    });
  }

  BoardFakeScripted board{2};
};

TEST_F(FallingStepFixture, DecreaseLatchesAtFirstSatisfyingSample) {
  // Construct with target 250 and falling direction; reference at "now" = 0
  const auto arr =
      SampleArrayLarge(board, Microseconds(0), Brightness(250),
                       Direction::kDecrease);

  // First sample at or below target is index 4; the satisfy run starts there
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 4u);
  EXPECT_EQ(arr.latency_, Milliseconds(4));

  // 4 pre-target + 1 latch + 40 extras + 9 tail = 54 samples after latch + 1
  EXPECT_EQ(arr.samples_cnt_, 55u);

  // Spot-check the medians on either side of the falling edge
  EXPECT_EQ(arr.samples_[0].Median(), Brightness(400));
  EXPECT_EQ(arr.samples_[4].Median(), Brightness(180));
}
