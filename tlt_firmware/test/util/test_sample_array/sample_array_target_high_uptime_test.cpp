// Test sample times at high uptime for SampleArray
//
// A test of the stream's reference-relative timing, observed through
// SampleArray. With a 64-bit clock, a reference far past the 32-bit range
// still names each ms window and each sample's elapsed time correctly.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board/board.h"
#include "data_types.h"
#include "util/ms_window.h"
#include "util/sample_array.h"
#include "util/util.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::Brightness;
using typing_latency_tester::Direction;
using typing_latency_tester::kSamplesSmall;
using typing_latency_tester::SampleArraySmall;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;

/// Test: Sample times remain correct when sampling runs above the 32-bit range.
TEST(SamplingAtHighUptime, SampleTimesAreCorrectAtHighUptime) {
  // Start the clock just past the 32-bit range. BoardFake's default stream
  // is flat at 40, so samples are constant
  BoardFake board{5};
  board.delayMicroseconds(Microseconds(0x1'0000'0000ull));

  // Capture reference after advancing the clock; it matches "now" so sample
  // 0's Time() is zero
  const auto reference = board.micros();
  ASSERT_GT(reference.count(), 0xFFFF'FFFFull)
      << "clock did not exceed the 32-bit range — Microseconds is not 64-bit";

  // Target 100 with rising direction; brightness is constant 40, never
  // satisfies
  const auto arr = SampleArraySmall(board, reference,
                                    SubSampleFromCodes(Brightness(100)),
                                    Direction::kIncrease);

  // Worst-case fallback fires: full Small array, latency pinned to last slot
  EXPECT_EQ(arr.samples_cnt_, kSamplesSmall);
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, kSamplesSmall - 1);
  EXPECT_EQ(arr.latency_, Milliseconds(kSamplesSmall - 1));
  EXPECT_FALSE(arr.has_cross_);

  // Each sample's reference-relative Time() advances 1 ms, well above the
  // 32-bit range — correct only if the window arithmetic is 64-bit wide
  EXPECT_EQ(arr.samples_[0].Time(), Microseconds(0));
  EXPECT_EQ(arr.samples_[3].Time(), Microseconds(3'000));
  EXPECT_EQ(arr.samples_[4].Time(), Microseconds(4'000));
  EXPECT_EQ(arr.samples_[19].Time(), Microseconds(19'000));

  // Median is the fake stream's constant 40 on every sample
  EXPECT_EQ(arr.samples_[0].Median(), Brightness(40));
  EXPECT_EQ(arr.samples_[4].Median(), Brightness(40));
}
