// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "key.h"

// #include <Keyboard.h>

#include <array>

namespace typing_latency_tester {
namespace key {

// Data for the Key to cursor motion mappings
namespace {
// Sentinel for unmodeled keys
constexpr int sentinel = -999;
// Helper to create array
struct KeyMove {
  const uint8_t key;
  const int move;
};
// The non-printable ASCII keys that we model
// constexpr auto key_moves = {
// KeyMove{KEY_BACKSPACE, -1},
// KeyMove{KEY_LEFT_ARROW, -1},
// KeyMove{KEY_DELETE, 0},
// KeyMove{KEY_RIGHT_ARROW, 1},
// };
// Map from Key to cursor move, implemented as array.
const std::array<int, 256> key_map = [] {
  std::array<int, 256> key_map;
  // Sentinel for keys not modeled
  key_map.fill(sentinel);
  // Printable ASCII move +1
  for (auto k = Key{' '}; k <= Key{'~'}; ++k) {
    key_map[k] = 1;
  }
  // Other modeled keys, as above
  // for (auto key : key_moves) {
  //   key_map[key.key] = key.move;
  // }
  return key_map;
}();
}  // namespace

// Access to above key to cursor move lookup array.
our::expected<int, bool> GetDelta(Key key) {
  const auto delta = key_map[key];
  if (delta == sentinel) {
    return our::unexpected<bool>(false);
  }
  return delta;
}

our::expected<int, bool> GetDelta(const Keys& keys) {
  auto cursor_delta = 0;
  for (auto k : keys) {
    if (auto delta = GetDelta(k))
      cursor_delta += *delta;
    else
      return our::unexpected<bool>(false);
  }
  return cursor_delta;
}

}  // namespace key
}  // namespace typing_latency_tester
