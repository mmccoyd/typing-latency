// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "key_delta.h"

#include <Keyboard.h>  // for KEY_XXX

namespace typing_latency_tester {
namespace key_delta {

// Keys and the cursor motions they create

// Left motion
static const Keys move_left_one_ = {
    KEY_BACKSPACE,
    KEY_LEFT_ARROW,
};
// No motion
static const Keys move_not_ = {
    KEY_DELETE,
};
// Right motion
static const Keys move_right_one_ = {KEY_RIGHT_ARROW};

// Static data to implement the lookup key_map

// Sentinel for unmodeled keys
static const int sentinel = -999;
// Map of cursor motion indexed by Key
static const std::array<int, 256> key_map = [] {
  std::array<int, 256> key_map;
  // Fill with sentinel
  key_map.fill(sentinel);
  // Set Keys we expect
  // Printable ASCII +1
  for (auto k = Key{' '}; k <= Key{'~'}; ++k) {
    key_map[k] = 1;
  }
  // Left moving -1
  for (const Key k : move_left_one_) {
    key_map[k] = -1;
  }
  // Not moving 0
  for (const Key k : move_not_) {
    key_map[k] = 0;
  }
  // Right moving +1
  for (const Key k : move_right_one_) {
    key_map[k] = 1;
  }
  return key_map;
}();

// Functions

our::expected<int, bool> GetDelta(Key key) {
  const auto delta = key_map[key];
  if (delta == sentinel) {
    return our::unexpected<bool>(false);
  }
  return delta;
}

our::expected<int, bool> GetDelta(const Keys& keys) {
  auto cursor = 0;
  for (auto k : keys) {
    if (auto delta = GetDelta(k))
      cursor += *delta;
    else
      return our::unexpected<bool>(false);
  }
  return cursor;
}

}  // namespace key_delta
}  // namespace typing_latency_tester
