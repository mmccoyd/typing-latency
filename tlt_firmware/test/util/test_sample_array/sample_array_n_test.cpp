// Test SampleArray(board, n) constructor against scripted brightness
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <vector>

#include "board_fake_scripted.h"
#include "data_types.h"
#include "util/sample_array.h"

using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::Brightness;
using typing_latency_tester::SampleArraySmall;
using typing_latency_tester::impl::Microseconds;

// One step per ms across 0..4 ms: each 1 ms window holds one scripted brightness
class FakeBoardScriptN : public ::testing::Test {
 protected:
  FakeBoardScriptN() {
    board.SetBrightnessTimeline({
        {Microseconds(0), Brightness(100)},
        {Microseconds(1'000), Brightness(200)},
        {Microseconds(2'000), Brightness(300)},
        {Microseconds(3'000), Brightness(400)},
        {Microseconds(4'000), Brightness(500)},
    });
  }

  BoardFakeScripted board{2};
};

/// Test: Asking for 0 samples returns an empty array.
TEST_F(FakeBoardScriptN, DoZero) {
  // Sample array asking for 0 samples
  const auto arr = SampleArraySmall(board, 0);

  // Should have 0 samples
  EXPECT_EQ(arr.samples_cnt_, 0u);
}

/// Test: Each 1 ms sample tracks the scripted brightness for that ms.
TEST_F(FakeBoardScriptN, TracksScriptedBrightnessAcrossMsBoundaries) {
  // Sample array asking for 4 samples
  const auto arr = SampleArraySmall(board, 4);

  // Should have 4 samples
  EXPECT_EQ(arr.samples_cnt_, 4u);

  // Each sample should fall fully inside its 1 ms step (9 reads, 50 us apart
  // span 400 us), so the median equals the scripted brightness for that ms.
  EXPECT_EQ(arr.samples_[0].Median(), Brightness(100));
  EXPECT_EQ(arr.samples_[1].Median(), Brightness(200));
  EXPECT_EQ(arr.samples_[2].Median(), Brightness(300));
  EXPECT_EQ(arr.samples_[3].Median(), Brightness(400));

  // There should be no variation within the sample
  EXPECT_EQ(arr.samples_[0].Mad(), Brightness(0));
  EXPECT_EQ(arr.samples_[1].Mad(), Brightness(0));

  // Sample i starts at i ms relative to the reference (board.micros() at ctor)
  EXPECT_EQ(arr.samples_[0].Time(), Microseconds(0));
  EXPECT_EQ(arr.samples_[1].Time(), Microseconds(1'000));
  EXPECT_EQ(arr.samples_[3].Time(), Microseconds(3'000));
}
