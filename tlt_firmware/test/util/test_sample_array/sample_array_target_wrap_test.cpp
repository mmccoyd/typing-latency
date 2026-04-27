// Test sample times when micros() wraps for SampleArray
//
// Really a test of Sample's reference-relative timing, but observed through
// SampleArray. Microseconds is a uint32_t; subtracting reference from a wrapped
// micros() must still yield the correct elapsed duration via modular arith.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board/board.h"
#include "data_types.h"
#include "util/sample_array.h"
#include "util/util.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::Brightness;
using typing_latency_tester::Direction;
using typing_latency_tester::kSamplesSmall;
using typing_latency_tester::SampleArraySmall;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;

/// Test: Sample times remain correct when micros() wraps mid-array.
TEST(WrapDuringSampling, SampleTimesAreCorrectAcrossMicrosWrap) {
  // Place the wrap point between sample 3 (board ends at start + 4000 us) and
  // sample 4. Pre-advance by (UINT32_MAX + 1) - 4000 us so sample 4 starts at
  // board.micros() == 0. BoardFake's Read() returns Brightness{10}, so samples
  // are constant
  BoardFake board{5};
  board.delayMicroseconds(Microseconds(0xFFFF'FFFFull - 4'000 + 1));

  // Capture reference after advancing the clock; it matches "now" so sample
  // 0's Time() is zero before the wrap
  const auto reference = board.micros();

  // Target 100 with rising direction; brightness is constant 10, never
  // satisfies
  const auto arr =
      SampleArraySmall(board, reference, Brightness(100), Direction::kIncrease);

  // Worst-case fallback fires: full Small array, latency pinned to last slot
  EXPECT_EQ(arr.samples_cnt_, kSamplesSmall);
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, kSamplesSmall - 1);
  EXPECT_EQ(arr.latency_, Milliseconds(kSamplesSmall - 1));

  // Sample 0..3 are pre-wrap; sample 4 straddles the wrap and is the key
  // case — its uint32_t Time = (small post-wrap micros) - (large reference)
  // must still resolve to 4 ms via modular subtraction. Sample 19 confirms
  // the constructor's elapsed-time alignment keeps cadence after the wrap
  EXPECT_EQ(arr.samples_[0].Time(), Microseconds(0));
  EXPECT_EQ(arr.samples_[3].Time(), Microseconds(3'000));
  EXPECT_EQ(arr.samples_[4].Time(), Microseconds(4'000));
  EXPECT_EQ(arr.samples_[19].Time(), Microseconds(19'000));

  // Median is the constant Brightness{10} from BoardFake on every sample
  EXPECT_EQ(arr.samples_[0].Median(), Brightness(10));
  EXPECT_EQ(arr.samples_[4].Median(), Brightness(10));
}
