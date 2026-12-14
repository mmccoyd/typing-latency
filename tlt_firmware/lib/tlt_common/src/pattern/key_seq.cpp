// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern/key_seq.h"

namespace typing_latency_tester {

namespace key {

std::expected<int, NotModeled> GetDelta(const KeySeq& keys) {
  auto cursor_delta = 0;
  for (auto k : keys) {
    // If modeled, add to tally
    if (auto delta = GetDelta(k))
      cursor_delta += *delta;
    else
      return std::unexpected(NotModeled{});
  }
  return cursor_delta;
}

}  // namespace key
}  // namespace typing_latency_tester
