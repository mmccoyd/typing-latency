// Test key::GetDelta: the cursor model, and that shipped patterns balance.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "extern/hid.h"
#include "pattern/key.h"
#include "pattern/key_seq.h"
#include "pattern/pattern.h"
#include "pattern/pattern_list.h"

namespace typing_latency_tester {

namespace {

/// Returns every shipped pattern, in list order.
std::vector<const Pattern*> ShippedPatterns() {
  PatternList patterns;
  const std::string first_name = patterns.Current().name;
  std::vector<const Pattern*> shipped;

  // Walk the list once, until Next() wraps back to the first pattern.
  const Pattern* pattern = &patterns.Current();
  do {
    shipped.push_back(pattern);
    pattern = &patterns.Next();
  } while (pattern->name != first_name);
  return shipped;
}

/// Returns the cursor change of `keys`, failing the test if one isn't modeled.
int DeltaOf(const Pattern& pattern, const char* sequence, const KeySeq& keys) {
  const auto delta = key::GetDelta(keys);
  EXPECT_TRUE(delta.has_value())
      << pattern.name << ": " << sequence << " uses a key that isn't modeled";
  return delta.value_or(0);
}

}  // namespace

/// Test: A printable key moves the cursor one right, shifted or not.
TEST(GetDelta, PrintableKeysMoveOneRight) {
  for (const Key& key :
       {Base(HID_KEY_A), Base(HID_KEY_0), Base(HID_KEY_SPACE),
        Base(HID_KEY_SLASH), Shift(HID_KEY_A), Shift(HID_KEY_5)}) {
    const auto delta = key::GetDelta(key);
    ASSERT_TRUE(delta.has_value()) << "keycode " << int{key.keycode};
    EXPECT_EQ(*delta, 1) << "keycode " << int{key.keycode};
  }
}

/// Test: Each editing and movement key moves the cursor as an editor does.
TEST(GetDelta, EditingAndMovementKeys) {
  // Left arrow and backspace step back, right arrow forward
  EXPECT_EQ(key::GetDelta(Base(HID_KEY_ARROW_LEFT)), -1);
  EXPECT_EQ(key::GetDelta(Base(HID_KEY_BACKSPACE)), -1);
  EXPECT_EQ(key::GetDelta(Base(HID_KEY_ARROW_RIGHT)), 1);

  // Delete removes the character ahead, so the cursor stays
  EXPECT_EQ(key::GetDelta(Base(HID_KEY_DELETE)), 0);
}

/// Test: A key outside the model has no cursor change to give.
TEST(GetDelta, OtherKeysAreNotModeled) {
  // Keys the model leaves out
  EXPECT_FALSE(key::GetDelta(Base(HID_KEY_ESCAPE)).has_value());
  EXPECT_FALSE(key::GetDelta(Base(HID_KEY_ARROW_UP)).has_value());
  EXPECT_FALSE(key::GetDelta(Base(HID_KEY_TAB)).has_value());

  // Shift is modeled on printable keys only
  EXPECT_FALSE(key::GetDelta(Shift(HID_KEY_ARROW_LEFT)).has_value());
  EXPECT_FALSE(key::GetDelta(Shift(HID_KEY_BACKSPACE)).has_value());

  // Any modifier other than left shift, alone or with it
  EXPECT_FALSE(
      key::GetDelta(Key{KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_A}).has_value());
  EXPECT_FALSE(
      key::GetDelta(Key{KEYBOARD_MODIFIER_LEFTSHIFT | KEYBOARD_MODIFIER_LEFTALT,
                        HID_KEY_A})
          .has_value());
}

/// Test: A sequence's change is the sum of its keys' changes.
TEST(GetDelta, SequenceSumsItsKeys) {
  const KeySeq keys = {Base(HID_KEY_A), Base(HID_KEY_B), Base(HID_KEY_C),
                       Base(HID_KEY_ARROW_LEFT)};
  EXPECT_EQ(key::GetDelta(keys), 2);

  // No keys, no movement
  EXPECT_EQ(key::GetDelta(KeySeq{}), 0);
}

/// Test: One key outside the model leaves the whole sequence unmodeled.
TEST(GetDelta, SequenceWithAnUnmodeledKeyIsNotModeled) {
  const KeySeq keys = {Base(HID_KEY_A), Base(HID_KEY_B), Base(HID_KEY_ARROW_UP),
                       Base(HID_KEY_C)};
  EXPECT_FALSE(key::GetDelta(keys).has_value());
}

/// Test: Every shipped pattern returns the cursor to where it started.
///
/// The clear leaves the cursor at the sensor,
/// sensor to A and back nets to nothing,
/// and so does A to B and back, so repeating a transition doesn't drift.
TEST(ShippedPatterns, CursorChangesBalance) {
  for (const Pattern* pattern : ShippedPatterns()) {
    const int clear =
        DeltaOf(*pattern, "clear_and_at_sensor", pattern->clear_and_at_sensor);
    const int a_from_sensor =
        DeltaOf(*pattern, "a_from_sensor", pattern->a_from_sensor);
    const int b_from_a = DeltaOf(*pattern, "b_from_a", pattern->b_from_a);
    const int a_from_b = DeltaOf(*pattern, "a_from_b", pattern->a_from_b);
    const int sensor_from_a =
        DeltaOf(*pattern, "sensor_from_a", pattern->sensor_from_a);

    EXPECT_EQ(clear, 0) << pattern->name << ": the clear doesn't realign";
    EXPECT_EQ(a_from_sensor + sensor_from_a, 0)
        << pattern->name << ": sensor to A and back drifts";
    EXPECT_EQ(b_from_a + a_from_b, 0)
        << pattern->name << ": A to B and back drifts";
  }
}

}  // namespace typing_latency_tester
