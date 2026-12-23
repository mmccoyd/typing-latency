// Test the start message's goal, ranges, and fail reasons as printed.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// The baselines are measured on a scripted board.

#include <gtest/gtest.h>

#include <span>
#include <sstream>
#include <string>
#include <vector>

#include "_shared/board_fake_scripted.h"
#include "_shared/print_text.h"
#include "baseline.h"
#include "data_types.h"
#include "pal/board.h"
#include "pattern/patterns_active.h"
#include "report/message.h"

using typing_latency_tester::Baseline;
using typing_latency_tester::BoardFakeScripted;
using typing_latency_tester::GoalFail;
using typing_latency_tester::PatternsActive;
using typing_latency_tester::PrintText;
using typing_latency_tester::RawBright;
using typing_latency_tester::ReadsError;
using typing_latency_tester::SendStartMsg;
using typing_latency_tester::impl::Microseconds;
using typing_latency_tester::impl::MicrosecondsF;

namespace {
/// When the scripted brightness steps from A's level to B's.
///
/// The fake board's clock moves only on delays and reads, so a baseline
/// samples A at about 800 ms and B at about 1,220 ms, after its settles.
constexpr Microseconds kAToB{1'000'000};

/// A scripted board whose stream stalls from a time on, to cut B short.
class BoardFakeStalling : public BoardFakeScripted {
 public:
  using BoardFakeScripted::BoardFakeScripted;

  /// Stalls every read span that starts at or after `kAToB`.
  [[nodiscard]] std::expected<Microseconds, ReadsError> CopyReads(
      Microseconds at, std::span<uint16_t> out) override {
    if (at >= kAToB) {
      return std::unexpected(ReadsError::kStalled);
    }
    return BoardFakeScripted::CopyReads(at, out);
  }
};

/// Measures a baseline on `board` scripted at A's level, then B's.
Baseline Measure(BoardFakeScripted& board, int32_t a_codes, int32_t b_codes) {
  board.SetBrightnessTimeline({
      {Microseconds(0), RawBright(a_codes)},
      {kAToB, RawBright(b_codes)},
  });
  return Baseline(board, PatternsActive().Current());
}

/// Returns the start message for `baseline`, as printed.
std::string StartText(BoardFakeScripted& board, const Baseline& baseline) {
  PrintText out;
  SendStartMsg(board, out, MicrosecondsF(10'000.0F), MicrosecondsF(10'000.0F),
               PatternsActive().Current(), baseline);
  return out.Text();
}

/// Returns the value printed for `key`, to its line's end, without a comma.
///
/// Empty if `key` isn't printed.
std::string Field(const std::string& text, const std::string& key) {
  const std::string tag = "\"" + key + "\": ";
  const auto at = text.find(tag);
  if (at == std::string::npos) {
    return "";
  }
  const auto start = at + tag.size();
  auto value = text.substr(start, text.find('\n', start) - start);
  if (!value.empty() && value.back() == ',') {
    value.pop_back();
  }
  return value;
}

/// Returns the printed message's lines other than the braces and last field.
///
/// Each must end in a comma for the JSON to parse.
std::vector<std::string> InnerLines(const std::string& text) {
  std::vector<std::string> lines;
  std::istringstream in(text);
  for (std::string line; std::getline(in, line);) {
    if (line != "{" && line != "}" &&
        line.find("\"device_message_us\"") == std::string::npos) {
      lines.push_back(line);
    }
  }
  return lines;
}

/// Expects every inner line of the message to end in a comma.
void ExpectCommasBeforeFooter(const std::string& text) {
  for (const auto& line : InnerLines(text)) {
    EXPECT_EQ(line.back(), ',') << "no comma after: " << line;
  }
}
}  // namespace

/// Test: Ranges well apart print a goal in both units and no reasons.
TEST(StartMsg, ApartPrintsGoalAndNoReasons) {
  BoardFakeScripted board{2};
  const auto baseline = Measure(board, 100, 200);
  ASSERT_FALSE(baseline.goal_fail().has_value());

  const auto text = StartText(board, baseline);

  EXPECT_EQ(Field(text, "bright_a_base_range"),
            R"({ "min": 100, "max": 100 })");
  EXPECT_EQ(Field(text, "bright_b_goal"), "167");
  EXPECT_EQ(Field(text, "bright_b_goal_subsample"), "2500");
  EXPECT_EQ(Field(text, "bright_fail_reason"), "");
  EXPECT_EQ(Field(text, "goal_fail_reason"), "");
  ExpectCommasBeforeFooter(text);
}

/// Test: Overlapping ranges print a null goal in both units.
///
/// They print low separation beside it.
TEST(StartMsg, OverlapPrintsNullGoal) {
  BoardFakeScripted board{2};
  const auto baseline = Measure(board, 100, 100);
  ASSERT_EQ(baseline.goal_fail(), GoalFail::kLowSeparation);

  const auto text = StartText(board, baseline);

  EXPECT_EQ(Field(text, "bright_b_goal"), "null");
  EXPECT_EQ(Field(text, "bright_b_goal_subsample"), "null");
  EXPECT_EQ(Field(text, "goal_fail_reason"), R"("low_separation")");
  EXPECT_EQ(Field(text, "bright_fail_reason"), "");
  ExpectCommasBeforeFooter(text);
}

/// Test: Ranges apart by less than the run needs keep their goal.
///
/// They print low separation beside it.
TEST(StartMsg, CloseKeepsGoalWithLowSeparation) {
  // A gap of 5 codes pads 25 units into it from B's 1,575
  BoardFakeScripted board{2};
  const auto baseline = Measure(board, 100, 105);

  const auto text = StartText(board, baseline);

  EXPECT_EQ(Field(text, "bright_b_goal_subsample"), "1550");
  EXPECT_EQ(Field(text, "bright_b_goal"), "103");
  EXPECT_EQ(Field(text, "goal_fail_reason"), R"("low_separation")");
  ExpectCommasBeforeFooter(text);
}

/// Test: A B baseline with no brightness prints nulls and both reasons.
///
/// Its means print as [null], and its range and the goal as null.
TEST(StartMsg, EmptyBPrintsNullsAndBothReasons) {
  BoardFakeStalling board{2};
  const auto baseline = Measure(board, 100, 200);
  ASSERT_EQ(baseline.goal_fail(), GoalFail::kSamplingFailed);

  const auto text = StartText(board, baseline);

  EXPECT_EQ(Field(text, "bright_b_base_mean"), "[null]");
  EXPECT_EQ(Field(text, "bright_b_base_range"), "null");
  EXPECT_EQ(Field(text, "bright_a_base_range"),
            R"({ "min": 100, "max": 100 })");
  EXPECT_EQ(Field(text, "bright_b_goal"), "null");
  EXPECT_EQ(Field(text, "bright_b_goal_subsample"), "null");
  EXPECT_EQ(Field(text, "bright_fail_reason"), R"("stalled")");
  EXPECT_EQ(Field(text, "goal_fail_reason"), R"("sampling_failed")");
  ExpectCommasBeforeFooter(text);
}
