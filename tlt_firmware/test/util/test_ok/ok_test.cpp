// Test Ok: a `std::expected` as a `std::optional` of its value.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util/ok.h"

#include <gtest/gtest.h>

#include <optional>

#include "data_types.h"

using typing_latency_tester::Ok;
using typing_latency_tester::impl::OffsetUs;
using typing_latency_tester::impl::SpanOf;
using typing_latency_tester::impl::SpanUs;

/// Test: A value comes through as the optional's value.
TEST(Ok, KeepsAValue) { EXPECT_EQ(Ok(SpanOf(OffsetUs{7'237})), SpanUs{7'237}); }

/// Test: An error comes through as empty.
TEST(Ok, DropsAnError) { EXPECT_EQ(Ok(SpanOf(OffsetUs{-1})), std::nullopt); }

/// Test: It runs at compile time, as `SpanOf` does.
TEST(Ok, IsConstexpr) {
  constexpr auto span = Ok(SpanOf(OffsetUs{12}));
  static_assert(span.has_value());
  EXPECT_EQ(*span, SpanUs{12});
}
