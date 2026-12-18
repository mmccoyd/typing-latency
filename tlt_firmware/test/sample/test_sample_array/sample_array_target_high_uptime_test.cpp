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
#include "sample/latency.h"
#include "sample/ms_window.h"
#include "sample/sample_array.h"
#include "sample/util.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::Direction;
using typing_latency_tester::kSamplesSmall;
using typing_latency_tester::LatencyFail;
using typing_latency_tester::RawBright;
using typing_latency_tester::SampleArraySmall;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::impl::Microseconds;

/// Test: Sample times remain correct when sampling runs above the 32-bit range.
TEST(SamplingAtHighUptime, SampleTimesAreCorrectAtHighUptime) {
  // Start the clock just past the 32-bit range. BoardFake's default stream
  // is flat at 40, so samples are constant
  BoardFake board{5};
  board.AdvanceClock(Microseconds(0x1'0000'0000ull));

  // Capture reference after advancing the clock; it matches "now" so sample
  // 0's time() is zero
  const auto reference = board.micros();
  ASSERT_GT(reference.count(), 0xFFFF'FFFFull)
      << "clock did not exceed the 32-bit range — Microseconds is not 64-bit";

  // Target 100 with rising direction; brightness is constant 40, never
  // satisfies
  auto arr = SampleArraySmall();
  arr.Fill(board, reference, SubSampleFromCodes(RawBright(100)),
           Direction::kIncrease);

  // Full Small array, with the last sample's latency as it never crossed
  EXPECT_EQ(arr.samples_cnt_, kSamplesSmall);
  EXPECT_EQ(arr.latency().idx, kSamplesSmall - 1);
  EXPECT_EQ(arr.latency().fail, LatencyFail::kNeverCrossed);
  EXPECT_FALSE(arr.latency().cross_us.has_value());

  // Each sample's reference-relative time() advances 1 ms, well above the
  // 32-bit range — correct only if the window arithmetic is 64-bit wide
  EXPECT_EQ(arr.samples_[0].time(), Microseconds(0));
  EXPECT_EQ(arr.samples_[3].time(), Microseconds(3'000));
  EXPECT_EQ(arr.samples_[4].time(), Microseconds(4'000));
  EXPECT_EQ(arr.samples_[19].time(), Microseconds(19'000));

  // Median is the fake stream's constant 40 on every sample
  EXPECT_EQ(arr.samples_[0].median(), RawBright(40));
  EXPECT_EQ(arr.samples_[4].median(), RawBright(40));
}
