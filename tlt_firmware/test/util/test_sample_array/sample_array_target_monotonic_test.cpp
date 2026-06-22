// Monotonic input test of SampleArray(..., brightness_tgt, ...)
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board_fake_scripted.h"
#include "config.h"
#include "data_types.h"
#include "util/sample_array.h"
#include "util/util.h"

using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::Brightness;
using typing_latency_tester::Direction;
using typing_latency_tester::SampleArrayLarge;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;

// === Increasing ===

/// Test: Increasing: latency index, latency, and how many read.
TEST(RisingStep, IncreaseLatchesAtFirstSatisfyingSample) {
  // Board: Low for first 5 ms, then strictly above the target
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(50)},
      {Microseconds(5'000), Brightness(150)},
  });

  // Sample with target 100 and rising direction; reference at "now" = 0
  const auto arr = SampleArrayLarge(board, Microseconds(0), Brightness(100),
                                    Direction::kIncrease);

  // Latency is 5 ms.
  // First sample at or above target is index 5; the satisfy run starts there
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 5u);
  EXPECT_EQ(arr.latency_, Milliseconds(5));

  // 5 pre-latch + 1 latch + 10 extra satisfying + 40 extra tail = 56
  EXPECT_EQ(arr.samples_cnt_,
            5u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);

  // Spot-check that the recorded medians track the scripted timeline
  EXPECT_EQ(arr.samples_[0].Median(), Brightness(50));
  EXPECT_EQ(arr.samples_[5].Median(), Brightness(150));
}

/// Test: 15 ms reference time: latency index, latency, and how many read.
TEST(RisingStepShiftedReference, IncreaseWithReference15000) {
  // Board: Timeline shifted forward to match the shifted reference;
  // sample i still sees brightness for absolute board time = 15000 + i ms
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(15'000), Brightness(50)},
      {Microseconds(20'000), Brightness(150)},
  });

  // Advance the fake clock so "now" == reference; sample 0's Time() is 0
  board.delayMicroseconds(Microseconds(15'000));

  // Sample
  const auto arr = SampleArrayLarge(board, Microseconds(15'000),
                                    Brightness(100), Direction::kIncrease);

  // Latency is 5 ms
  // Behaves identically as when reference=0. As Time() is reference-relative.
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 5u);
  EXPECT_EQ(arr.latency_, Milliseconds(5));
  EXPECT_EQ(arr.samples_cnt_,
            5u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);
}

/// Test: Sub-ms reference time, check shifted sample alignment.
//
// Reference time will be: 3,200 us.
// With sub-ms phase 200 us (3'200 = 3 ms + 200 us).
//
// Call sample array some time after that.
// The constructor captures elapsed = micros - reference
// as an unsigned value, so reference must be
// at or before "now" — otherwise the elapsed value wraps to a huge number
TEST(RisingStepShiftedReference, IncreaseWithReference3200) {
  // Board: Timeline anchored at the reference, with the rising edge 5 ms later
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(3'200), Brightness(50)},
      {Microseconds(8'200), Brightness(150)},
  });

  // Pre-advance 700 us past reference so the constructor must add 300 us of
  // alignment delay to land on the next ms-from-reference boundary
  board.delayMicroseconds(Microseconds(3'900));

  const auto arr = SampleArrayLarge(board, Microseconds(3'200), Brightness(100),
                                    Direction::kIncrease);

  // Sample 0's Time() is 1 ms (700 us already elapsed + 300 us alignment),
  // so the rising edge at +5 ms lands on sample 4
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 4u);
  EXPECT_EQ(arr.latency_, Milliseconds(5));
  EXPECT_EQ(arr.samples_cnt_,
            4u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);
}

// === Decreasing ===

/// Test: Decreasing: how many read and latency index.
TEST(FallingStep, DecreaseLatchesAtFirstSatisfyingSample) {
  // Board: high for first 4 ms, then strictly below target.
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(400)},
      {Microseconds(4'000), Brightness(180)},
  });

  // Construct with target 250 and falling direction; reference at "now" = 0
  const auto arr = SampleArrayLarge(board, Microseconds(0), Brightness(250),
                                    Direction::kDecrease);

  // First sample at or below target is index 4; the satisfy run starts there
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 4u);
  EXPECT_EQ(arr.latency_, Milliseconds(4));

  // 4 pre-latch + 1 latch + 10 extra satisfying + 40 extra tail = 55
  EXPECT_EQ(arr.samples_cnt_,
            4u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);

  // Spot-check the medians on either side of the falling edge
  EXPECT_EQ(arr.samples_[0].Median(), Brightness(400));
  EXPECT_EQ(arr.samples_[4].Median(), Brightness(180));
}
