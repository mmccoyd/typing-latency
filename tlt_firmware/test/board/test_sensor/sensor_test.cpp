// Test Sensor and SensorArduino
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board/board.h"
#include "pal/board.h"

using Board = typing_latency_tester::Board;
using BoardNative = typing_latency_tester::BoardNative;

// User of sensor
class TakesASensor {
 public:
  explicit TakesASensor(const Board& board) : board_(board) {}

  uint32_t UseSensor() const { return board_.Read(); }

 private:
  const Board& board_;
};

TEST(Board, PassAsBaseAndReturnAValue) {
  // Concrete class
  const Board& board = BoardNative(2);

  // Ensure it compiles, runs, and returns a value.
  auto fred = TakesASensor(board);
  uint32_t val = fred.UseSensor();
  // No test of value, as it could change if we update code
  (void)val;
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);

  if (RUN_ALL_TESTS())
    ;

  return 0;
}
