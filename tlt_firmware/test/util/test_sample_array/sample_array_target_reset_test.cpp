// Test reset on excursion for SampleArray(..., brightness_tgt, ...)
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

/// Test: One-sample dip restarts the in-target counter; latch is the second
/// rise.
TEST(RiseDipRise, IncreaseResetsInTargetCounterOnExcursion) {
  // Rise above target, dip back below for one sample, rise again — confirms
  // a partial run of in-target samples gets cleared on excursion
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(100)},      // below tgt: samples 0,1
      {Microseconds(2'000), Brightness(450)},  // above tgt: samples 2..5
      {Microseconds(6'000), Brightness(100)},  // dip below: sample 6
      {Microseconds(7'000), Brightness(450)},  // above again: sample 7..
  });

  // Target 300, rising direction; one-sample dip should restart the count
  const auto arr = SampleArrayLarge(board, Microseconds(0), Brightness(300),
                                    Direction::kIncrease);

  // Latch comes from the second rise (sample 7), not the truncated first run
  EXPECT_TRUE(arr.has_latency_);
  EXPECT_EQ(arr.latency_idx_, 7u);
  EXPECT_EQ(arr.latency_, Milliseconds(7));

  // 7 pre-latch + 1 latch + extra satisfying + extra tail
  EXPECT_EQ(arr.samples_cnt_,
            7u + 1u + kSamplesExtraSatisfy + kSamplesExtraTail);

  // Sanity-check the dip and the ramps on either side
  EXPECT_EQ(arr.samples_[5].Median(), Brightness(450));
  EXPECT_EQ(arr.samples_[6].Median(), Brightness(100));
  EXPECT_EQ(arr.samples_[7].Median(), Brightness(450));
}
