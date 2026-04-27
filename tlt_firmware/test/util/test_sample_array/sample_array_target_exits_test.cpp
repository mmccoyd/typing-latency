// Test exit conditions for SampleArray(..., brightness_tgt, ...)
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
using typing_latency_tester::kSamplesSmall;
using typing_latency_tester::SampleArrayLarge;
using typing_latency_tester::SampleArraySmall;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;

/// Test: Never satisfies target across full Small array; falls back to worst
/// case.
TEST(BelowTargetForever, FallsBackToWorstCaseLatency) {
  // Brightness stays below target for the full Small array — never satisfies
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(150)},
  });

  // Target 500, rising direction; brightness stays at 150 — never satisfied
  const auto arr = SampleArraySmall(board, Microseconds(0), Brightness(500),
                                    Direction::kIncrease);

  // Loop fills the full Small array
  EXPECT_EQ(arr.samples_cnt_, kSamplesSmall);

  // Worst-case fallback: latency_idx_ pinned to last slot, latency_ from time
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, kSamplesSmall - 1);
  EXPECT_EQ(arr.latency_, Milliseconds(kSamplesSmall - 1));
}

/// Test: First sample already past target; latches at index 0.
TEST(AboveTargetFromStart, StopsAfterSatisfyAndExtraWindow) {
  // Brightness above target from the very first sample — latches at index 0
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(175)},
  });

  // Target 75, rising direction; first sample already past target
  const auto arr = SampleArrayLarge(board, Microseconds(0), Brightness(75),
                                    Direction::kIncrease);

  // Latch is sample 0
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 0u);
  EXPECT_EQ(arr.latency_, Milliseconds(0));

  // Stops once samples_cnt_ - (latency_idx_ + 1) ==
  // kSamplesExtraSatisfy + kSamplesExtraTail
  EXPECT_EQ(arr.samples_cnt_,
            0u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);
}
