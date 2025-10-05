// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "patt2.h"

#include <Keyboard.h>  // for KEY_XXX

// === KeyDeltas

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

// KeyDelta: Lookup map and sentinel
const int KeyDeltas::sentinel_ = -999;
const std::array<int, 256> KeyDeltas::map_ = [] {
  std::array<int, 256> map;
  // Fill with sentinel
  map.fill(sentinel_);
  // Set Keys we expect
  // Printable ASCII +1
  for (auto k = Key{' '}; k <= Key{'~'}; ++k) {
    map[k] = 1;
  }
  // Left moving -1
  for (const Key k : move_left_one_) {
    map[k] = -1;
  }
  // Not moving 0
  for (const Key k : move_not_) {
    map[k] = 0;
  }
  // Right moving +1
  for (const Key k : move_right_one_) {
    map[k] = 1;
  }
  return map;
}();

// KeyDeltas: Functions
int KeyDeltas::GetDelta(Key key) {
  const auto delta = map_[key];
  if (delta == sentinel_) {
    // return bail;  // TODO use expected wrapper
  }
  return delta;
}

// int DeltaKeys(std::vector<Key> keys) {
//   auto delta = 0;
//   for (Key key : keys) {
//     auto move = map_[key];
//     if (move == sentinel_) {
//       return bail;
//   }
//   delta += move;
//   return delta; // TODO use expected wrapper
// }
