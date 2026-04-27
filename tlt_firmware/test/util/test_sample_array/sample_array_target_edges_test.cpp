// Test boundary semantics of SampleArray(..., brightness_tgt, ...)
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

/// Test: Hitting and never passing target is sufficient. Increasing.
TEST(RisingStepEqual, IncreaseTreatsExactTargetAsSatisfied) {
  // Rising step that lands exactly on the target. Equality case for kIncrease
  // (predicate is strict <, so equal must count as satisfied)
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(400)},      // below: samples 0..2
      {Microseconds(3'000), Brightness(600)},  // exactly at tgt: samples 3..
  });

  // Target 600, rising direction; post-step brightness equals tgt exactly
  const auto arr = SampleArrayLarge(board, Microseconds(0), Brightness(600),
                                    Direction::kIncrease);

  // Latch at sample 3 — equal-to-target counts (predicate is brightness < tgt)
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 3u);
  EXPECT_EQ(arr.latency_, Milliseconds(3));

  // 3 pre-latch + 1 latch + extra satisfying + extra tail
  EXPECT_EQ(arr.samples_cnt_,
            3u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);
}

/// Test: Hitting and never passing target is sufficient. Decreasing.
TEST(FallingStepEqual, DecreaseTreatsExactTargetAsSatisfied) {
  // Falling step that lands exactly on the target. Equality case for kDecrease
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(900)},      // above: samples 0,1
      {Microseconds(2'000), Brightness(700)},  // exactly at tgt: samples 2..
  });

  // Target 700, falling direction; predicate is tgt < brightness, so equal
  // counts
  const auto arr = SampleArrayLarge(board, Microseconds(0), Brightness(700),
                                    Direction::kDecrease);

  // Latch at sample 2 — equal-to-target satisfies on the falling side too
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 2u);
  EXPECT_EQ(arr.latency_, Milliseconds(2));

  // 2 pre-latch + 1 latch + extra satisfying + extra tail
  EXPECT_EQ(arr.samples_cnt_,
            2u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);
}

/// Test: Latency ms conversion at a non-trivial latch index.
TEST(DelayedRise, LatencyMsTracksLatchIndex) {
  // Latch deep enough into the array that latency_ms is non-trivial — guards
  // the count() / 1'000 conversion at a non-zero, non-boundary index
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(20)},       // below tgt: samples 0..7
      {Microseconds(8'000), Brightness(120)},  // above tgt: samples 8..
  });

  // Target 80, rising direction; latch should land at sample 8
  const auto arr = SampleArrayLarge(board, Microseconds(0), Brightness(80),
                                    Direction::kIncrease);

  // latency_ is sample[idx].Time() / 1000 — verifies the ms conversion
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 8u);
  EXPECT_EQ(arr.latency_, Milliseconds(8));

  // 8 pre-latch + 1 latch + extra satisfying + extra tail
  EXPECT_EQ(arr.samples_cnt_,
            8u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);
}
