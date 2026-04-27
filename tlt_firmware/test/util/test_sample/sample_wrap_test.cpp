// Test Sample's reference-relative Time() across uint32_t micros wrap
//
// Sample::Time() is `board.micros() - reference`, both uint32_t. Modular
// subtraction must produce the correct elapsed duration even when the
// board clock wraps between reference capture and sample construction.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board/board.h"
#include "data_types.h"
#include "util/sample.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::Brightness;
using typing_latency_tester::Sample;
using typing_latency_tester::impl::Microseconds;

// Reference is placed 1000 us before uint32_t wrap; sample taken 5000 us
// later (4000 us after wrap)
TEST(SampleSpansMicrosWrap, ModestElapsedAcrossWrap) {
  // Advance fake clock to 1000 us before the wrap point
  BoardFake board{5};
  board.delayMicroseconds(Microseconds(0xFFFF'FFFFull - 1'000 + 1));
  const auto reference = board.micros();

  // Advance another 5000 us — crosses the wrap; board.micros() lands at 4000
  board.delayMicroseconds(Microseconds(5'000));

  // Sample captures elapsed = (4000 us post-wrap) - (large reference)
  const auto sample = Sample(board, reference);

  EXPECT_EQ(sample.Time(), Microseconds(5'000));
  // BoardFake's Read() always returns Brightness{10}
  EXPECT_EQ(sample.Median(), Brightness(10));
}

// Reference 100 us before wrap, sample taken instantly — Time() = 0
TEST(SampleSpansMicrosWrap, ZeroElapsedNearWrap) {
  BoardFake board{5};
  board.delayMicroseconds(Microseconds(0xFFFF'FFFFull - 100 + 1));
  const auto reference = board.micros();

  // No further advance — sample is taken at reference
  const auto sample = Sample(board, reference);

  EXPECT_EQ(sample.Time(), Microseconds(0));
}

// Multi-second elapsed across wrap — exercises the high-bit range
TEST(SampleSpansMicrosWrap, LargeElapsedAcrossWrap) {
  // Reference at 1000 us before wrap, then advance 2'000'000'000 us
  BoardFake board{5};
  board.delayMicroseconds(Microseconds(0xFFFF'FFFFull - 1'000 + 1));
  const auto reference = board.micros();

  // 2 seconds advance — crosses the wrap; board.micros() lands at 1'999'999'000
  board.delayMicroseconds(Microseconds(2'000'000'000u));

  // Modular subtraction recovers the full 2-second elapsed
  const auto sample = Sample(board, reference);

  EXPECT_EQ(sample.Time(), Microseconds(2'000'000'000u));
}
