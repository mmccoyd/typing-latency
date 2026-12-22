// Test the fake board's sensor stream and clock through the Board base.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <cstdint>
#include <span>
#include <tuple>

#include "board/board.h"
#include "data_types.h"
#include "pal/board.h"

using typing_latency_tester::Board;
using typing_latency_tester::BoardFake;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;
using typing_latency_tester::impl::SpanMs;
using typing_latency_tester::impl::SpanUs;

// User of sensor: one read of the stream, through the base class
class TakesASensor {
 public:
  explicit TakesASensor(Board& board) : board_(board) {}

  [[nodiscard]] uint16_t UseSensor() const {
    uint16_t read = 0;
    (void)board_.CopyReads(Microseconds(1'000), std::span{&read, 1});
    return read;
  }

 private:
  Board& board_;
};

/// Test: Client code can get a sensor read through the board base class.
TEST(Board, SensorReadThroughBase) {
  // Concrete class
  BoardFake board = BoardFake(2);

  // Ensure it compiles, runs, and returns a value.
  auto fred = TakesASensor(board);
  uint16_t val = fred.UseSensor();
  // No test of value, as it could change if we update code
  std::ignore = val;
}

/// Test: Time advances when delay is called.
TEST(Board, TimeAdvances) {
  // Concrete class
  BoardFake board = BoardFake(2);

  // Assert initial time is 0
  EXPECT_EQ(board.micros(), Microseconds(0));
  EXPECT_EQ(board.millis(), Milliseconds(0));

  board.delay(SpanMs{10});

  // Time is now 10ms
  EXPECT_EQ(board.micros(), Microseconds(10000));
  EXPECT_EQ(board.millis(), Milliseconds(10));
}

/// Test: Board microseconds count past the 32-bit boundary without wrapping.
TEST(Board, MicrosDoNotWrapAt32Bits) {
  BoardFake board = BoardFake(2);

  // Initial microseconds is 0
  EXPECT_EQ(board.micros(), Microseconds(0));

  // Jump to the 32-bit max microseconds, the most a span delay could reach
  auto max_uint32 = 0xFFFFFFFFull;
  board.AdvanceClock(Microseconds(max_uint32));
  EXPECT_EQ(board.micros(), Microseconds(max_uint32));

  // One more microsecond crosses 2^32, and the 64-bit clock keeps counting
  // rather than wrapping back to 0.
  board.delayMicroseconds(SpanUs{1});
  EXPECT_EQ(board.micros(), Microseconds(max_uint32 + 1));
  EXPECT_GT(board.micros().count(), 0xFFFFFFFFull)
      << "clock wrapped at 2^32 — Microseconds is not 64-bit";
}
