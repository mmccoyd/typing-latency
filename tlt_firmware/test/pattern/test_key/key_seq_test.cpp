// Test KeySeq: the fixed-capacity sequence of keys a pattern types.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern/key_seq.h"

#include <gtest/gtest.h>

#include <vector>

#include "extern/hid.h"
#include "pattern/key.h"

namespace typing_latency_tester {

namespace {

// A sequence is built at compile time.
static_assert(KeySeq{}.size() == 0);
static_assert(KeySeq{Base(HID_KEY_A), Shift(HID_KEY_3)}.size() == 2);

/// Test: An empty sequence has no keys to walk.
TEST(KeySeq, EmptyHasNoKeys) {
  const KeySeq keys;
  EXPECT_EQ(keys.size(), 0u);
  EXPECT_EQ(keys.begin(), keys.end());
}

/// Test: A sequence holds as many keys as its capacity.
TEST(KeySeq, HoldsItsFullCapacity) {
  // Sixteen keys, to match `kCapacity`: a change there needs one here.
  const KeySeq keys = {
      Base(HID_KEY_A), Base(HID_KEY_A), Base(HID_KEY_A), Base(HID_KEY_A),
      Base(HID_KEY_A), Base(HID_KEY_A), Base(HID_KEY_A), Base(HID_KEY_A),
      Base(HID_KEY_A), Base(HID_KEY_A), Base(HID_KEY_A), Base(HID_KEY_A),
      Base(HID_KEY_A), Base(HID_KEY_A), Base(HID_KEY_A), Base(HID_KEY_A)};
  EXPECT_EQ(keys.size(), KeySeq::kCapacity);
  EXPECT_EQ(keys.end() - keys.begin(), 16);
}

/// Test: A range-for visits the keys in the order they were given.
TEST(KeySeq, WalksItsKeysInOrder) {
  const KeySeq keys = {Base(HID_KEY_SPACE), Shift(HID_KEY_3),
                       Base(HID_KEY_BACKSPACE)};
  ASSERT_EQ(keys.size(), 3u);

  // Collect what the walk yields, modifier beside keycode.
  std::vector<uint8_t> modifiers;
  std::vector<uint8_t> keycodes;
  for (const Key& key : keys) {
    modifiers.push_back(key.modifier);
    keycodes.push_back(key.keycode);
  }
  EXPECT_EQ(modifiers, (std::vector<uint8_t>{0, key::kLeftShift, 0}));
  EXPECT_EQ(keycodes, (std::vector<uint8_t>{HID_KEY_SPACE, HID_KEY_3,
                                            HID_KEY_BACKSPACE}));
}

}  // namespace
}  // namespace typing_latency_tester
