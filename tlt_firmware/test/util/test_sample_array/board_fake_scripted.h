// BoardFake whose Read() returns a scripted, time-keyed brightness
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_TEST_UTIL_TEST_SAMPLE_ARRAY_BOARD_FAKE_SCRIPTED_H_
#define TLT_FIRMWARE_TEST_UTIL_TEST_SAMPLE_ARRAY_BOARD_FAKE_SCRIPTED_H_

#include <algorithm>
#include <utility>
#include <vector>

#include "board/board.h"
#include "data_types.h"
#include "pal/board.h"

namespace typing_latency_tester {

/// BoardFake variant whose Read() follows a piecewise-constant time line.
///
/// Caller supplies a list of (time, brightness) steps sorted ascending by
/// time. Read() returns the brightness from the latest step whose time is
/// less than or equal to the current micros(). Before the first step (or
/// when the time line is empty), Read() returns Brightness{0}.
///
/// Example: {
///   {Microseconds(1'000), Brightness(200)},
///   {Microseconds(2'000), Brightness(100)},
/// }
///
/// Would return 0; until
/// starting at 1'000, return 200;
/// then at and after 2'000 return 100.
class BoardFakeScripted : public BoardFake {
 public:
  /// One step in the scripted brightness time line
  struct Step {
    impl::Microseconds at;
    Brightness value;
  };

  // Inherit BoardFake's (uint32_t) constructor
  using BoardFake::BoardFake;

  /// Replace the brightness time line. Steps must be sorted by `at` ascending.
  void SetBrightnessTimeline(std::vector<Step> timeline) {
    timeline_ = std::move(timeline);
  }

  /// Return the brightness from the latest step at or before now
  [[nodiscard]] Brightness Read() const override {
    const auto now = micros();
    // Find first step strictly after now; the one before it is the answer
    const auto next = std::upper_bound(
        timeline_.begin(), timeline_.end(), now,
        [](impl::Microseconds t, const Step& s) { return t < s.at; });
    if (next == timeline_.begin()) {
      return Brightness{0};
    }
    return std::prev(next)->value;
  }

 private:
  std::vector<Step> timeline_;
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_TEST_UTIL_TEST_SAMPLE_ARRAY_BOARD_FAKE_SCRIPTED_H_
