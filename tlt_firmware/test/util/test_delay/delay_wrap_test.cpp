// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include "board/board.h"
#include "data_types.h"
#include "util/refresh_delay.h"

using typing_latency_tester::BoardFake;
using typing_latency_tester::RefreshDelay;
using typing_latency_tester::impl::Microseconds;

/// Test: Delay works even when board.micros() wraps around.
TEST(DelayWrap, SubIntervalAcrossMicrosWrap) {
  // 100 Hz fixture inlined: a single test at this Hz, no setup reuse
  BoardFake board{5};
  RefreshDelay delay{board, 100, 4, 10};

  // Move clock to 1200 us before the uint32 wrap point and start the delay
  const auto start_delay = Microseconds(0xFFFF'FFFFull - 1'200 + 1);
  const auto expected_end_micros = Microseconds(800);
  board.delayMicroseconds(start_delay);
  delay.SetStart();

  // First sub interval target is 1,000, lands 1,000 us after start
  auto target = delay.DelayUntil(0, 1);
  EXPECT_EQ(target.count(), 1'000) << "DelayUntil target is not 1000";
  Microseconds sub_0 = board.micros();
  EXPECT_EQ(sub_0.count(), start_delay.count() + 1'000);

  // Third sub interval target wraps the clock to 800
  auto target2 = delay.DelayUntil(0, 2);
  EXPECT_EQ(target2.count(), 2'000) << "DelayUntil target is not 2000";
  Microseconds end_micros = board.micros();
  EXPECT_EQ(end_micros.count(), expected_end_micros.count())
      << "DelayUntil did not get us to the expected time after wrap";
}
