//
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "patt2.h"

#include <Keyboard.h>

// KeyDeltas: Motion keys.
const Keys KeyDeltas::move_left_one_ = {
    // From Keyboard
    KEY_BACKSPACE,
    KEY_LEFT_ARROW,
};
const Keys KeyDeltas::move_right_one_ = {
    // From Keyboard
    KEY_DELETE, KEY_RIGHT_ARROW};

// KeyDelta: Lookup map and sentinel
const int KeyDeltas::sentinel_ = -999;
const std::array<int, 256> KeyDeltas::map_ = [] {
  std::array<int, 256> map;
  map.fill(sentinel_);
  // Set Keys we expect
  // Printable ASCII +1
  for (auto k = Key{' '}; k <= Key{'~'}; ++k) {
    map[k] = 1;
  }
  // Right moving +1
  for (const Key k : move_right_one_) {
    map[k] = 1;
  }
  // Left moving -1
  for (const Key k : move_left_one_) {
    map[k] = -1;
  }
  return map;
}();

// KeyDeltas: Functions
int KeyDeltas::DeltaKey(Key key) {
  auto delta = map_[key];
  if (delta == sentinel_) {
    // return bail;  // TODO use expected wrapper
  }
  return delta;
};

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
