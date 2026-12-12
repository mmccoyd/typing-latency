// Test BoardFake::CopyReads: the fake sensor stream's blocking, source,
// tiling, and lap
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

#include "board/board.h"
#include "data_types.h"
#include "pal/board.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::kReadPeriod;
using typing_latency_tester::ReadsError;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::SpanUs;

namespace {

/// Reads in a 1 ms window.
constexpr size_t kWindow = 500;

/// A source that encodes its own time, so each read says when it was taken.
uint16_t TimeAsRead(Microseconds at) {
  return static_cast<uint16_t>(at.count() / kReadPeriod.count());
}

}  // namespace

/// Test: A span in the future blocks, advancing the clock to its end.
TEST(CopyReads, BlocksUntilTheSpanHasLanded) {
  BoardFake board{2};
  std::array<uint16_t, kWindow> reads{};

  const auto first =
      board.CopyReads(Microseconds(1'000), kWindow, reads.data());

  ASSERT_TRUE(first.has_value());
  EXPECT_EQ(*first, Microseconds(1'000));
  EXPECT_EQ(board.micros(), Microseconds(2'000));
}

/// Test: A span already landed doesn't move the clock.
TEST(CopyReads, PastSpanLeavesTheClock) {
  BoardFake board{2};
  board.delayMicroseconds(SpanUs{5'000});
  std::array<uint16_t, kWindow> reads{};

  const auto first =
      board.CopyReads(Microseconds(1'000), kWindow, reads.data());

  ASSERT_TRUE(first.has_value());
  EXPECT_EQ(board.micros(), Microseconds(5'000));
}

/// Test: Each read is the source at its own time, a period apart.
TEST(CopyReads, ReadsAreTheSourceAtEachReadsTime) {
  BoardFake board{2};
  board.set_read_source(TimeAsRead);
  std::array<uint16_t, kWindow> reads{};

  ASSERT_TRUE(board.CopyReads(Microseconds(1'000), kWindow, reads.data()));

  EXPECT_EQ(reads[0], TimeAsRead(Microseconds(1'000)));
  EXPECT_EQ(reads[1], TimeAsRead(Microseconds(1'000) + kReadPeriod));
  EXPECT_EQ(reads[kWindow - 1],
            TimeAsRead(Microseconds(1'000) + kReadPeriod * (kWindow - 1)));
}

/// Test: Spans asked for 1 ms apart tile with no read shared or skipped.
TEST(CopyReads, MsSpansTile) {
  BoardFake board{2};
  board.set_read_source(TimeAsRead);
  std::array<uint16_t, kWindow> ms0{};
  std::array<uint16_t, kWindow> ms1{};

  ASSERT_TRUE(board.CopyReads(Microseconds(500), kWindow, ms0.data()));
  ASSERT_TRUE(board.CopyReads(Microseconds(1'500), kWindow, ms1.data()));

  EXPECT_EQ(ms1[0], ms0[kWindow - 1] + 1);
}

/// Test: The flag bit passes through from the source.
TEST(CopyReads, FlaggedReadKeepsItsBit) {
  BoardFake board{2};
  board.set_read_source([](Microseconds) { return uint16_t{0x8000 | 40}; });
  std::array<uint16_t, 1> reads{};

  ASSERT_TRUE(board.CopyReads(Microseconds(0), 1, reads.data()));

  EXPECT_EQ(reads[0], 0x8000 | 40);
}

/// Test: A span older than the ring keeps is lapped.
TEST(CopyReads, OlderThanTheRingIsLapped) {
  BoardFake board{2};
  board.delayMicroseconds(BoardFake::kRingSpan + SpanUs{1'000});
  std::array<uint16_t, kWindow> reads{};

  const auto first = board.CopyReads(Microseconds(0), kWindow, reads.data());

  ASSERT_FALSE(first.has_value());
  EXPECT_EQ(first.error(), ReadsError::kLapped);
}

/// Test: A span just inside the ring is still served.
TEST(CopyReads, JustInsideTheRingIsServed) {
  BoardFake board{2};
  board.delayMicroseconds(BoardFake::kRingSpan);
  std::array<uint16_t, kWindow> reads{};

  EXPECT_TRUE(board.CopyReads(Microseconds(0), kWindow, reads.data()));
}
