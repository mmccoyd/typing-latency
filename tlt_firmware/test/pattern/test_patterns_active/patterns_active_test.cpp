// Test PatternsActive: the current pattern among those `config.h` lists.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern/patterns_active.h"

#include <gtest/gtest.h>

#include <cstddef>

#include "config.h"
#include "pattern/pattern.h"

namespace typing_latency_tester {

namespace {

/// Test: The current pattern starts as the first active one.
TEST(PatternsActive, StartsAtFirstActive) {
  const PatternsActive patterns_active;
  EXPECT_EQ(&patterns_active.Current(), kPatternsActive.front());
}

/// Test: Next visits each active pattern in order, then wraps to the first.
TEST(PatternsActive, NextVisitsEachThenWraps) {
  PatternsActive patterns_active;

  // Each step after the first lands on the next entry of the list.
  for (size_t i = 1; i < kPatternsActive.size(); ++i) {
    const Pattern& next = patterns_active.Next();
    EXPECT_EQ(&next, kPatternsActive[i]) << "at step " << i;
    EXPECT_EQ(&patterns_active.Current(), kPatternsActive[i]);
  }

  // One more step, from the last entry, returns to the first.
  EXPECT_EQ(&patterns_active.Next(), kPatternsActive.front());
}

}  // namespace

}  // namespace typing_latency_tester
