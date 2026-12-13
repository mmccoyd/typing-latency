// Test the ms window reduction: histogram median and MAD, trimmed-mean
// subsamples, flagged reads, and the window over the fake stream
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "sample/ms_window.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <numeric>
#include <tuple>

#include "benchmark/synthetic_sensor.h"
#include "board/board.h"
#include "data_types.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::CleanedBright;
using typing_latency_tester::CodesFromSubSample;
using typing_latency_tester::kReadPeriod;
using typing_latency_tester::kReadsPerMs;
using typing_latency_tester::kSubSampleReads;
using typing_latency_tester::kSubSampleScale;
using typing_latency_tester::kSubSamplesPerMs;
using typing_latency_tester::kSubSampleTrim;
using typing_latency_tester::RawBright;
using typing_latency_tester::ReadsError;
using typing_latency_tester::Reduce;
using typing_latency_tester::ReduceMs;
using typing_latency_tester::SubSampleCenterUs;
using typing_latency_tester::SubSampleFromCodes;
using typing_latency_tester::SyntheticSensor;
using typing_latency_tester::WindowIdxOf;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::OffsetUs;
using typing_latency_tester::impl::SpanUs;

namespace {

using Reads = std::array<uint16_t, kReadsPerMs>;

/// Returns a window of one level throughout.
Reads Flat(uint16_t level) {
  Reads reads;
  reads.fill(level);
  return reads;
}

/// Returns a window of the sensor's reads from time 0, a period apart.
Reads FromSensor(const SyntheticSensor& sensor) {
  Reads reads;
  for (size_t i = 0; i < reads.size(); ++i) {
    reads[i] = sensor(kReadPeriod * i);
  }
  return reads;
}

/// Median and MAD by sorting, the slow reference for the histogram walks.
///
/// Both are the upper middle, `sorted[count / 2]`.
struct Sorted {
  uint16_t median;
  uint16_t mad;
};
Sorted BySorting(Reads reads) {
  std::sort(reads.begin(), reads.end());
  const uint16_t median = reads[reads.size() / 2];
  for (auto& read : reads) {
    read = static_cast<uint16_t>(std::abs(read - median));
  }
  std::sort(reads.begin(), reads.end());
  return {median, reads[reads.size() / 2]};
}

/// Returns subsample `k`'s trimmed sum by sorting.
///
/// It's the slow reference for the selections:
/// the middle `kSubSampleScale` of its sorted reads.
CleanedBright TrimmedBySorting(const Reads& reads, size_t k) {
  std::array<uint16_t, kSubSampleReads> block;
  std::copy_n(reads.begin() + k * kSubSampleReads, kSubSampleReads,
              block.begin());
  std::sort(block.begin(), block.end());
  const auto first = block.begin() + kSubSampleTrim;
  return CleanedBright{
      std::accumulate(first, first + kSubSampleScale, int32_t{0})};
}

}  // namespace

/// Test: Subsample centers tile the window centered on the ms's stamp.
TEST(SubSampleCenterUs, TilesTheCenteredWindow) {
  EXPECT_EQ(SubSampleCenterUs(0, 0), OffsetUs{-475});
  EXPECT_EQ(SubSampleCenterUs(0, kSubSamplesPerMs - 1), OffsetUs{475});
  EXPECT_EQ(SubSampleCenterUs(1, 0), OffsetUs{525});
  EXPECT_EQ(SubSampleCenterUs(7, 15), OffsetUs{7'275});
}

/// Test: An offset maps to the ms whose centered window holds it.
///
/// So the half-ms edges round up, and ms 0's first half maps to 0.
TEST(WindowIdxOf, RoundsToTheNearestMs) {
  EXPECT_EQ(WindowIdxOf(OffsetUs{-500}).value(), 0u);
  EXPECT_EQ(WindowIdxOf(OffsetUs{-1}).value(), 0u);
  EXPECT_EQ(WindowIdxOf(OffsetUs{499}).value(), 0u);
  EXPECT_EQ(WindowIdxOf(OffsetUs{500}).value(), 1u);
  EXPECT_EQ(WindowIdxOf(OffsetUs{10'499}).value(), 10u);
  EXPECT_EQ(WindowIdxOf(OffsetUs{10'500}).value(), 11u);
  // Round trip: every subsample center is in its own ms
  EXPECT_EQ(WindowIdxOf(SubSampleCenterUs(7, 0)).value(), 7u);
  EXPECT_EQ(WindowIdxOf(SubSampleCenterUs(7, kSubSamplesPerMs - 1)).value(),
            7u);
}

/// Test: An offset before ms 0's window opens has no window.
///
/// It's an error rather than ms 0.
TEST(WindowIdxOf, BeforeTheFirstWindowIsAnError) {
  EXPECT_FALSE(WindowIdxOf(OffsetUs{-501}).has_value());
  EXPECT_FALSE(WindowIdxOf(OffsetUs{-10'000}).has_value());
}

/// Test: The trim of 5 leaves a middle of 15, the subsample's unit.
TEST(SubSampleFromCodes, UnitIsTheMiddleCount) {
  EXPECT_EQ(kSubSampleScale, 15u);
  EXPECT_EQ(SubSampleFromCodes(RawBright{1000}), CleanedBright{15'000});
}

/// Test: A flat window reduces to its level with no spread.
TEST(Reduce, FlatWindowIsItsLevel) {
  const auto window = Reduce(Flat(1234), Microseconds(5'000));

  EXPECT_EQ(window.sample.time(), Microseconds(5'000));
  EXPECT_EQ(window.sample.median(), RawBright{1234});
  EXPECT_EQ(window.sample.mad(), RawBright{0});
  EXPECT_EQ(window.sample.mean(), SubSampleFromCodes(RawBright{1234}));
  EXPECT_EQ(window.flagged, 0);
  for (const auto& sub : window.sub_samples) {
    EXPECT_EQ(sub, SubSampleFromCodes(RawBright{1234}));
  }
}

/// Test: The histogram's median and MAD match sorting near saturation.
///
/// The coarse walk matters near the top of the range.
TEST(Reduce, MedianAndMadMatchSortingNearSaturation) {
  SyntheticSensor sensor;
  sensor.before = 3'900;
  sensor.step_at = Microseconds(1'000'000);
  sensor.noise = 60;
  const auto reads = FromSensor(sensor);

  const auto window = Reduce(reads, Microseconds(0));
  const auto expected = BySorting(reads);

  EXPECT_EQ(window.sample.median().value(), expected.median);
  EXPECT_EQ(window.sample.mad().value(), expected.mad);
}

/// Test: The same at the bottom, where the noise clamps at code 0.
TEST(Reduce, MedianAndMadMatchSortingAtZero) {
  SyntheticSensor sensor;
  sensor.before = 30;
  sensor.step_at = Microseconds(1'000'000);
  sensor.noise = 60;
  const auto reads = FromSensor(sensor);

  const auto window = Reduce(reads, Microseconds(0));
  const auto expected = BySorting(reads);

  EXPECT_EQ(window.sample.median().value(), expected.median);
  EXPECT_EQ(window.sample.mad().value(), expected.mad);
}

/// Test: A window leaves nothing in the histogram for the next.
///
/// The next starts clean at a level the first one filled.
TEST(Reduce, NextWindowStartsClean) {
  SyntheticSensor sensor;
  sensor.before = 3'900;
  sensor.step_at = Microseconds(1'000'000);
  sensor.noise = 60;
  // Only what this window leaves behind matters, not its result
  std::ignore = Reduce(FromSensor(sensor), Microseconds(0));

  const auto window = Reduce(Flat(3'900), Microseconds(1'000));

  EXPECT_EQ(window.sample.median(), RawBright{3'900});
  EXPECT_EQ(window.sample.mad(), RawBright{0});
}

/// Test: Under noise, each subsample's two selections match sorting.
TEST(Reduce, TrimmedSumMatchesSortingUnderNoise) {
  SyntheticSensor sensor;
  sensor.before = 1'000;
  sensor.step_at = Microseconds(1'000'000);
  sensor.noise = 40;
  const auto reads = FromSensor(sensor);

  const auto window = Reduce(reads, Microseconds(0));

  for (size_t k = 0; k < kSubSamplesPerMs; ++k) {
    EXPECT_EQ(window.sub_samples[k], TrimmedBySorting(reads, k))
        << "subsample " << k;
  }
}

/// Test: A step on a subsample boundary splits the subsamples at it.
TEST(Reduce, StepSplitsTheSubSamples) {
  SyntheticSensor sensor;
  sensor.before = 400;
  sensor.after = 2000;
  sensor.step_at = kReadPeriod * (kReadsPerMs / 2);

  const auto window = Reduce(FromSensor(sensor), Microseconds(0));

  for (size_t k = 0; k < kSubSamplesPerMs; ++k) {
    const RawBright expected{k < kSubSamplesPerMs / 2 ? 400 : 2000};
    EXPECT_EQ(window.sub_samples[k], SubSampleFromCodes(expected))
        << "subsample " << k;
  }
  // Half and half: the upper middle is the first read of the after level
  EXPECT_EQ(window.sample.median(), RawBright{2000});
}

/// Test: A step part way through the ms blends the mean, not the median.
///
/// The mean is the light the window averaged,
/// where the median snaps to the larger side.
TEST(Reduce, MeanBlendsAStepTheMedianSnaps) {
  SyntheticSensor sensor;
  sensor.before = 400;
  sensor.after = 2000;
  sensor.step_at = kReadPeriod * (8 * kSubSampleReads);

  const auto window = Reduce(FromSensor(sensor), Microseconds(0));

  // Eight subsamples at 400 and twelve at 2000
  EXPECT_EQ(window.sample.mean(),
            SubSampleFromCodes(RawBright{(8 * 400 + 12 * 2000) / 20}));
  EXPECT_EQ(window.sample.median(), RawBright{2000});
}

/// Test: The mean keeps the sub-code part whole codes would round away.
TEST(Reduce, MeanKeepsItsSubCodePart) {
  // One subsample 4 codes high is 60 units over the ms's 20, so 3 each
  auto reads = Flat(1000);
  std::fill_n(reads.begin(), kSubSampleReads, uint16_t{1004});

  const auto window = Reduce(reads, Microseconds(0));

  EXPECT_EQ(window.sample.mean(), CleanedBright{15 * 1000 + 3});
}

/// Test: The wire's whole codes round half up.
///
/// 7.5 of the 15 units a code can't occur, so 7 rounds down and 8 up.
TEST(CodesFromSubSample, RoundsHalfUp) {
  EXPECT_EQ(CodesFromSubSample(CleanedBright{15 * 1000}), RawBright{1000});
  EXPECT_EQ(CodesFromSubSample(CleanedBright{15 * 1000 + 7}), RawBright{1000});
  EXPECT_EQ(CodesFromSubSample(CleanedBright{15 * 1000 + 8}), RawBright{1001});
}

/// Test: A step inside a subsample blends in proportion.
///
/// A median would snap to whichever side holds more reads.
TEST(Reduce, StepInsideASubSampleBlends) {
  SyntheticSensor sensor;
  sensor.before = 400;
  sensor.after = 2000;
  sensor.step_at = kReadPeriod * (7 * kSubSampleReads + 10);

  const auto window = Reduce(FromSensor(sensor), Microseconds(0));

  // Ten reads before the step and fifteen after; the trim takes five of
  // each, so the middle is 5 × 400 + 10 × 2000
  EXPECT_EQ(window.sub_samples[6], SubSampleFromCodes(RawBright{400}));
  EXPECT_EQ(window.sub_samples[7], CleanedBright{22'000});
  EXPECT_EQ(window.sub_samples[8], SubSampleFromCodes(RawBright{2000}));
}

/// Test: One wild read in a subsample lands in the trim and doesn't move it.
TEST(Reduce, WildTailReadIsRejected) {
  auto reads = Flat(1000);
  reads[3 * kSubSampleReads + 7] = 4095;

  const auto window = Reduce(reads, Microseconds(0));

  EXPECT_EQ(window.sub_samples[3], SubSampleFromCodes(RawBright{1000}));
  EXPECT_EQ(window.sample.median(), RawBright{1000});
  EXPECT_EQ(window.sample.mad(), RawBright{0});
  EXPECT_EQ(window.sample.mean(), SubSampleFromCodes(RawBright{1000}));
}

/// Test: One more wild read than the trim on a side leaks in.
///
/// It leaks at the weight of one read, not as a snap to the wild value.
TEST(Reduce, WildReadsPastTheTrimLeakOneReadsWorth) {
  auto reads = Flat(1000);
  for (size_t i = 0; i < kSubSampleTrim + 1; ++i) {
    reads[3 * kSubSampleReads + 2 * i] = 4095;
  }

  const auto window = Reduce(reads, Microseconds(0));

  // Fourteen of the middle at 1000 and the top rank at 4095
  EXPECT_EQ(window.sub_samples[3], CleanedBright{14 * 1000 + 4095});
}

/// Test: A flagged read is left out of every reduction and counted.
TEST(Reduce, FlaggedReadIsLeftOut) {
  auto reads = Flat(1000);
  reads[7] = 0x8000 | 4095;

  const auto window = Reduce(reads, Microseconds(0));

  EXPECT_EQ(window.flagged, 1);
  EXPECT_EQ(window.sub_samples[0], SubSampleFromCodes(RawBright{1000}));
  EXPECT_EQ(window.sample.median(), RawBright{1000});
  EXPECT_EQ(window.sample.mad(), RawBright{0});
}

/// Test: A flagged read shrinks the trim, the low side first.
///
/// The middle stays 15 reads.
TEST(Reduce, FlaggedReadShrinksTheTrimLowSideFirst) {
  // Subsample 0 counts up from 1000, so each rank is its own value
  auto reads = Flat(1000);
  for (size_t i = 0; i < kSubSampleReads; ++i) {
    reads[i] = static_cast<uint16_t>(1000 + i);
  }
  const auto whole = Reduce(reads, Microseconds(0));
  // Flag the top read: 24 kept, trimmed 4 low and 5 high
  reads[kSubSampleReads - 1] |= 0x8000;
  const auto flagged = Reduce(reads, Microseconds(0));

  // All 25: the middle is 1005 through 1019. One fewer at the top drops
  // one fewer at the bottom, so the middle slides to 1004 through 1018.
  EXPECT_EQ(whole.sub_samples[0], CleanedBright{15 * 1012});
  EXPECT_EQ(flagged.sub_samples[0], CleanedBright{15 * 1011});
}

/// Test: A subsample with fewer than 15 unflagged reads takes the ms median.
///
/// It takes the median in its unit, and one with exactly 15 sums them all.
TEST(Reduce, MostlyFlaggedSubSampleFallsBackToMsMedian) {
  // Subsample 2 sits at 3000 in a window at 1000, so the fallback shows
  auto reads = Flat(1000);
  for (size_t i = 0; i < kSubSampleReads; ++i) {
    reads[2 * kSubSampleReads + i] = 3000;
  }
  for (size_t i = 0; i < kSubSampleReads - kSubSampleScale; ++i) {
    reads[2 * kSubSampleReads + i] |= 0x8000;
  }
  const auto at_floor = Reduce(reads, Microseconds(0));
  reads[2 * kSubSampleReads + kSubSampleReads - kSubSampleScale] |= 0x8000;
  const auto below = Reduce(reads, Microseconds(0));

  EXPECT_EQ(at_floor.sample.median(), RawBright{1000});
  EXPECT_EQ(at_floor.sub_samples[2], SubSampleFromCodes(RawBright{3000}));
  EXPECT_EQ(below.sub_samples[2], SubSampleFromCodes(RawBright{1000}));
}

/// Test: A subsample with every read flagged takes the ms median.
TEST(Reduce, AllFlaggedSubSampleFallsBackToMsMedian) {
  auto reads = Flat(1000);
  for (size_t i = 0; i < kSubSampleReads; ++i) {
    reads[2 * kSubSampleReads + i] = 0x8000;
  }

  const auto window = Reduce(reads, Microseconds(0));

  EXPECT_EQ(window.flagged, kSubSampleReads);
  EXPECT_EQ(window.sub_samples[2], SubSampleFromCodes(RawBright{1000}));
}

/// Test: Ms n of a reference is the window centered on its stamp.
///
/// Checked over the fake stream.
TEST(ReduceMs, WindowIsCenteredOnTheStamp) {
  BoardFake board{2};
  SyntheticSensor sensor;
  sensor.before = 400;
  sensor.after = 2000;
  sensor.step_at = Microseconds(12'000);  // ms 2's stamp from the reference
  board.set_read_source(sensor);

  const auto ms1 = ReduceMs(board, Microseconds(10'000), 1);
  const auto ms2 = ReduceMs(board, Microseconds(10'000), 2);

  ASSERT_TRUE(ms1.has_value());
  ASSERT_TRUE(ms2.has_value());
  EXPECT_EQ(ms1->sample.time(), Microseconds(1'000));
  EXPECT_EQ(ms1->sample.median(), RawBright{400});
  EXPECT_EQ(ms2->sample.time(), Microseconds(2'000));
  // The step at the stamp: the first half of ms 2's window is before it
  EXPECT_EQ(ms2->sub_samples[kSubSamplesPerMs / 2 - 1],
            SubSampleFromCodes(RawBright{400}));
  EXPECT_EQ(ms2->sub_samples[kSubSamplesPerMs / 2],
            SubSampleFromCodes(RawBright{2000}));
  // The clock sits at the end of ms 2's window
  EXPECT_EQ(board.micros(), Microseconds(12'500));
}

/// Test: The stream's error comes through.
TEST(ReduceMs, LappedPropagates) {
  BoardFake board{2};
  board.delayMicroseconds(SpanUs{30'000});

  const auto window = ReduceMs(board, Microseconds(1'000), 0);

  ASSERT_FALSE(window.has_value());
  EXPECT_EQ(window.error(), ReadsError::kLapped);
}
