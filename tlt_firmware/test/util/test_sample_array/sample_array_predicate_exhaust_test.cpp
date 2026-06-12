// Test SampleArray(board, reference, finished) when finished() never fires
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board_fake_scripted.h"
#include "data_types.h"
#include "util/sample_array.h"

using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::Brightness;
using typing_latency_tester::kSamplesSmall;
using typing_latency_tester::SampleArraySmall;
using typing_latency_tester::impl::Microseconds;

/// Test: predicate==false drives the loop to exhaustion without
/// overshooting samples_cnt_ past the array capacity.
TEST(SampleArrayPredicateExhaust, CountClampsToCapacity) {
  // Any brightness; predicate ignores it.
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {Microseconds(0), Brightness(100)},
  });

  // finished() returns false forever -> loop runs to max_size().
  const auto arr = SampleArraySmall(
      board, Microseconds(0), [](Brightness) { return false; });

  EXPECT_EQ(arr.samples_cnt_, kSamplesSmall);
}
