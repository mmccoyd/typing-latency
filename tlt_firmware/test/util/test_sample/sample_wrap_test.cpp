// Test Sample's reference-relative Time() at high uptime
//
// Sample::Time() is `board.micros() - reference`. With a 64-bit clock the
// elapsed duration stays correct even when the board runs far past the 32-bit
// range, where a narrower clock would have wrapped between reference capture
// and sample construction.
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

// Reference above the 32-bit range; sample taken 5000 us later
TEST(SampleAtHighUptime, ModestElapsed) {
  // Advance the fake clock just past the 32-bit range
  BoardFake board{5};
  board.delayMicroseconds(Microseconds(0x1'0000'0000ull + 1'000));
  const auto reference = board.micros();
  ASSERT_GT(reference.count(), 0xFFFF'FFFFull)
      << "clock did not exceed the 32-bit range — Microseconds is not 64-bit";

  // Advance another 5000 us
  board.delayMicroseconds(Microseconds(5'000));

  // Sample captures elapsed = now - reference
  const auto sample = Sample(board, reference);

  EXPECT_EQ(sample.Time(), Microseconds(5'000));
  // BoardFake's Read() always returns Brightness{10}
  EXPECT_EQ(sample.Median(), Brightness(10));
}

// Reference above the 32-bit range, sample taken instantly — Time() = 0
TEST(SampleAtHighUptime, ZeroElapsed) {
  BoardFake board{5};
  board.delayMicroseconds(Microseconds(0x1'0000'0000ull + 100));
  const auto reference = board.micros();
  ASSERT_GT(reference.count(), 0xFFFF'FFFFull)
      << "clock did not exceed the 32-bit range — Microseconds is not 64-bit";

  // No further advance — sample is taken at reference
  const auto sample = Sample(board, reference);

  EXPECT_EQ(sample.Time(), Microseconds(0));
}

// Multi-second elapsed well above the 32-bit range — exercises the high range
TEST(SampleAtHighUptime, LargeElapsed) {
  // Reference just past the 32-bit range, then advance 2'000'000'000 us
  BoardFake board{5};
  board.delayMicroseconds(Microseconds(0x1'0000'0000ull + 1'000));
  const auto reference = board.micros();
  ASSERT_GT(reference.count(), 0xFFFF'FFFFull)
      << "clock did not exceed the 32-bit range — Microseconds is not 64-bit";

  // 2 seconds advance
  board.delayMicroseconds(Microseconds(2'000'000'000u));

  // Subtraction recovers the full 2-second elapsed
  const auto sample = Sample(board, reference);

  EXPECT_EQ(sample.Time(), Microseconds(2'000'000'000u));
}
