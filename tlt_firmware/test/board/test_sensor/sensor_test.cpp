// Test Sensor and SensorArduino
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board/board.h"
#include "data_types.h"
#include "pal/board.h"

using typing_latency_tester::Board;
using typing_latency_tester::BoardFake;
using typing_latency_tester::Brightness;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::Milliseconds;

// User of sensor
class TakesASensor {
 public:
  explicit TakesASensor(const Board& board) : board_(board) {}

  [[nodiscard]] Brightness UseSensor() const { return board_.Read(); }

 private:
  const Board& board_;
};

/// Test: Client code can get board sensor value
TEST(Sensor, PassAsBaseAndReturnAValue) {
  // Concrete class
  const Board& board = BoardFake(2);

  // Ensure it compiles, runs, and returns a value.
  auto fred = TakesASensor(board);
  Brightness val = fred.UseSensor();
  // No test of value, as it could change if we update code
  (void)val;
}

/// Test: Time advances when call delay
TEST(Board, TimeAdvances) {
  // Concrete class
  BoardFake board = BoardFake(2);

  // Assert initial time is 0
  EXPECT_EQ(board.micros(), Microseconds(0));
  EXPECT_EQ(board.millis(), Milliseconds(0));

  board.delay(Milliseconds(10));

  // Time is now 10ms
  EXPECT_EQ(board.micros(), Microseconds(10000));
  EXPECT_EQ(board.millis(), Milliseconds(10));
}

/// Test: Board microseconds wrap like real board.
TEST(Board, MicrosWrap) {
  BoardFake board = BoardFake(2);

  // Initial microseconds is 0
  EXPECT_EQ(board.micros(), Microseconds(0));

  // Delay to max uint32 microseconds
  auto max_microseconds = 0xFFFFFFFFull;
  board.delayMicroseconds(Microseconds(max_microseconds));
  EXPECT_EQ(board.micros(), Microseconds(max_microseconds));

  // Delay 1 microsecond to wrap
  board.delayMicroseconds(Microseconds(1));
  EXPECT_EQ(board.micros(), Microseconds(0));

  // Delay 1 microsecond to get 1
  board.delayMicroseconds(Microseconds(1));
  EXPECT_EQ(board.micros(), Microseconds(1));
}
