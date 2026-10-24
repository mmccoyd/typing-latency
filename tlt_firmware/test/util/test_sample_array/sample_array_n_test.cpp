// Test SampleArray(board, n) constructor against scripted brightness
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <vector>

#include "board_fake_scripted.h"
#include "data_types.h"
#include "util/ms_window.h"
#include "util/sample_array.h"

using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::Brightness;
using typing_latency_tester::CleanedBright;
using typing_latency_tester::SampleArraySmall;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::impl::Microseconds;

namespace {
/// Where the clock stands when the array starts, its reference
constexpr Microseconds kStart{10'000};
}  // namespace

// One step per ms across 0..4 ms from the start, each on the half-ms
// where a window opens, so each 1 ms window holds one scripted brightness
class FakeBoardScriptN : public ::testing::Test {
 protected:
  FakeBoardScriptN() {
    board.SetBrightnessTimeline({
        {kStart - Microseconds(500), Brightness(100)},
        {kStart + Microseconds(500), Brightness(200)},
        {kStart + Microseconds(1'500), Brightness(300)},
        {kStart + Microseconds(2'500), Brightness(400)},
        {kStart + Microseconds(3'500), Brightness(500)},
    });
    board.delayMicroseconds(kStart);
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

  // Each window falls fully inside its step, so the median equals the
  // scripted brightness for that ms
  EXPECT_EQ(arr.samples_[0].Median(), Brightness(100));
  EXPECT_EQ(arr.samples_[1].Median(), Brightness(200));
  EXPECT_EQ(arr.samples_[2].Median(), Brightness(300));
  EXPECT_EQ(arr.samples_[3].Median(), Brightness(400));

  // There should be no variation within the sample, and the mean is the
  // level too, in the sub-sample's unit
  EXPECT_EQ(arr.samples_[0].Mad(), Brightness(0));
  EXPECT_EQ(arr.samples_[1].Mad(), Brightness(0));
  EXPECT_EQ(arr.samples_[1].Mean(), SubSampleFromCodes(Brightness(200)));

  // Sample i is at i ms relative to the reference (board.micros() at ctor)
  EXPECT_EQ(arr.samples_[0].Time(), Microseconds(0));
  EXPECT_EQ(arr.samples_[1].Time(), Microseconds(1'000));
  EXPECT_EQ(arr.samples_[3].Time(), Microseconds(3'000));

  // The array blocked until its last window had landed, half a ms past
  // sample 3's time
  EXPECT_EQ(board.micros(), kStart + Microseconds(3'500));

  // The sub-samples spanned the four levels, in their unit
  const auto range = arr.ToMinMax();
  EXPECT_EQ(range.min, SubSampleFromCodes(Brightness(100)));
  EXPECT_EQ(range.max, SubSampleFromCodes(Brightness(400)));
}

/// Test: The range spans the sub-samples, not the ms means: a step inside
/// a window reaches it where the means stop short.
TEST(SubSampleRange, StepInsideAWindowWidensIt) {
  // Ms 1's window, 500 to 1,500 past the start, holds 100 for its first
  // half and 300 for its second, so its mean is 200 and its sub-samples
  // reach 300
  BoardFakeScripted board{2};
  board.SetBrightnessTimeline({
      {kStart - Microseconds(500), Brightness(100)},
      {kStart + Microseconds(1'000), Brightness(300)},
  });
  board.delayMicroseconds(kStart);

  const auto arr = SampleArraySmall(board, 2);

  ASSERT_EQ(arr.samples_cnt_, 2u);
  EXPECT_EQ(arr.samples_[1].Mean(), SubSampleFromCodes(Brightness(200)));
  const auto range = arr.ToMinMax();
  EXPECT_EQ(range.min, SubSampleFromCodes(Brightness(100)));
  EXPECT_EQ(range.max, SubSampleFromCodes(Brightness(300)));
}

/// Test: An empty array has a zero range.
TEST(SubSampleRange, EmptyIsZeros) {
  BoardFakeScripted board{2};
  board.delayMicroseconds(kStart);

  const auto arr = SampleArraySmall(board, 0);

  const auto range = arr.ToMinMax();
  EXPECT_EQ(range.min, CleanedBright(0));
  EXPECT_EQ(range.max, CleanedBright(0));
}
