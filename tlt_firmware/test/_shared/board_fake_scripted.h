// BoardFake whose sensor stream follows a scripted, time-keyed brightness.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_TEST__SHARED_BOARD_FAKE_SCRIPTED_H_
#define TLT_FIRMWARE_TEST__SHARED_BOARD_FAKE_SCRIPTED_H_

#include <algorithm>
#include <cstdint>
#include <utility>
#include <vector>

#include "board/board.h"
#include "data_types.h"
#include "pal/board.h"

namespace typing_latency_tester {

/// `BoardFake` whose stream reads follow a scripted brightness time line.
///
/// The time line is piecewise constant,
/// and is installed as the stream's `ReadSource`.
///
/// Caller supplies a list of (time, brightness) steps sorted ascending by
/// time. A read at a time is the brightness from the latest step at or
/// before it, as a 12-bit code with no flag. Before the first step (or
/// when the time line is empty), a read is 0.
///
/// Example: {
///   {Microseconds(1'000), RawBright(200)},
///   {Microseconds(2'000), RawBright(100)},
/// }
///
/// Would read 0; until
/// starting at 1'000, read 200;
/// then at and after 2'000 read 100.
///
/// Steps on half-ms boundaries from a `SampleArray`'s reference keep each
/// ms window at one level, since ms n's window opens half a ms before n.
class BoardFakeScripted : public BoardFake {
 public:
  /// One step in the scripted brightness time line.
  struct Step {
    impl::Microseconds at;
    RawBright value;
  };

  // Inherit BoardFake's (uint32_t) constructor
  using BoardFake::BoardFake;

  /// Replaces the brightness time line.
  ///
  /// Steps must be sorted by `at` ascending.
  void SetBrightnessTimeline(std::vector<Step> timeline) {
    set_read_source([timeline = std::move(timeline)](impl::Microseconds at) {
      return ValueAt(timeline, at);
    });
  }

 private:
  /// Returns the brightness from the latest step at or before `at`, as a read.
  static uint16_t ValueAt(const std::vector<Step>& timeline,
                          impl::Microseconds at) {
    // Find first step strictly after `at`; the one before it is the answer
    const auto next = std::upper_bound(
        timeline.begin(), timeline.end(), at,
        [](impl::Microseconds t, const Step& s) { return t < s.at; });
    if (next == timeline.begin()) {
      return 0;
    }
    return static_cast<uint16_t>(std::prev(next)->value.value());
  }
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_TEST__SHARED_BOARD_FAKE_SCRIPTED_H_
