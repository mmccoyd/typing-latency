// Test key::IsAllowed: the send guard on keycodes and modifiers.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern/key.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

#include "extern/hid.h"
#include "pattern/key_seq.h"
#include "pattern/pattern.h"
#include "pattern/patterns_defined.h"

using typing_latency_tester::Base;
using typing_latency_tester::Key;
using typing_latency_tester::KeySeq;
using typing_latency_tester::Pattern;
using typing_latency_tester::Shift;
using typing_latency_tester::key::GetDelta;
using typing_latency_tester::key::IsAllowed;
using typing_latency_tester::patterns::kDefined;

// The three enter usage IDs and tab, keycodes the tester never sends.
constexpr std::array<uint8_t, 4> kEnterAndTabKeycodes = {
    HID_KEY_ENTER, HID_KEY_KEYPAD_ENTER, HID_KEY_RETURN, HID_KEY_TAB};

// Every modifier bit except left shift, the only one the tester sends.
constexpr std::array<uint8_t, 7> kOtherModifiers = {
    KEYBOARD_MODIFIER_LEFTCTRL,   KEYBOARD_MODIFIER_LEFTALT,
    KEYBOARD_MODIFIER_LEFTGUI,    KEYBOARD_MODIFIER_RIGHTCTRL,
    KEYBOARD_MODIFIER_RIGHTSHIFT, KEYBOARD_MODIFIER_RIGHTALT,
    KEYBOARD_MODIFIER_RIGHTGUI};

namespace {

// The named keycodes the sweep uses are the usage IDs the user doc lists.
static_assert(HID_KEY_A == 0x04 && HID_KEY_Z == 0x1D);
static_assert(HID_KEY_1 == 0x1E && HID_KEY_0 == 0x27);
static_assert(HID_KEY_MINUS == 0x2D && HID_KEY_SLASH == 0x38);
static_assert(HID_KEY_BACKSPACE == 0x2A && HID_KEY_SPACE == 0x2C);

// Letters, digits, and symbols, each bare and shifted,
// plus bare Backspace and Space.
constexpr int kAllowedCount = (26 + 10 + 12) * 2 + 2;

/// Returns whether the allow list, as the user doc states it, has the key.
constexpr bool InDocumentedList(uint8_t modifier, uint8_t keycode) {
  // Letters, digits, and symbols: bare or with left Shift
  const bool printable = (HID_KEY_A <= keycode && keycode <= HID_KEY_Z) ||
                         (HID_KEY_1 <= keycode && keycode <= HID_KEY_0) ||
                         (HID_KEY_MINUS <= keycode && keycode <= HID_KEY_SLASH);
  if (printable) {
    return modifier == 0 || modifier == KEYBOARD_MODIFIER_LEFTSHIFT;
  }
  // Backspace and Space: bare only
  const bool bare_only =
      keycode == HID_KEY_BACKSPACE || keycode == HID_KEY_SPACE;
  return bare_only && modifier == 0;
}

}  // namespace

// A Key is built at compile time, as the pattern definitions need.
static_assert(Shift(HID_KEY_3).modifier ==
              typing_latency_tester::key::kLeftShift);
static_assert(Base(HID_KEY_3).modifier == 0);

/// Test: Plain and left-shifted printable keys pass the guard.
TEST(IsAllowed, AllowsBaseAndLeftShift) {
  EXPECT_TRUE(IsAllowed(Base(HID_KEY_A)));
  EXPECT_TRUE(IsAllowed(Shift(HID_KEY_A)));
  EXPECT_TRUE(IsAllowed(Shift(HID_KEY_3)));
  EXPECT_TRUE(IsAllowed(Base(HID_KEY_SLASH)));
  EXPECT_TRUE(IsAllowed(Shift(HID_KEY_EUROPE_1)));
}

/// Test: Backspace and Space pass bare and are refused with left shift.
TEST(IsAllowed, AllowsBackspaceAndSpaceOnlyBare) {
  EXPECT_TRUE(IsAllowed(Base(HID_KEY_BACKSPACE)));
  EXPECT_TRUE(IsAllowed(Base(HID_KEY_SPACE)));
  EXPECT_FALSE(IsAllowed(Shift(HID_KEY_BACKSPACE)));
  EXPECT_FALSE(IsAllowed(Shift(HID_KEY_SPACE)));
}

/// Test: Enter in its three forms and tab are refused, shifted or not.
TEST(IsAllowed, RefusesEnterAndTab) {
  for (const uint8_t keycode : kEnterAndTabKeycodes) {
    EXPECT_FALSE(IsAllowed(Base(keycode))) << "keycode " << int{keycode};
    EXPECT_FALSE(IsAllowed(Shift(keycode))) << "keycode " << int{keycode};
  }
}

/// Test: Movement, editing, and menu keys are refused, shifted or not.
TEST(IsAllowed, RefusesMovementAndEditingKeys) {
  for (const uint8_t keycode :
       {HID_KEY_ARROW_LEFT, HID_KEY_ARROW_RIGHT, HID_KEY_ARROW_UP,
        HID_KEY_ARROW_DOWN, HID_KEY_DELETE, HID_KEY_ESCAPE, HID_KEY_INSERT,
        HID_KEY_HOME, HID_KEY_END, HID_KEY_CAPS_LOCK, HID_KEY_F1,
        HID_KEY_APPLICATION, HID_KEY_PASTE, HID_KEY_NONE}) {
    EXPECT_FALSE(IsAllowed(Base(keycode))) << "keycode " << int{keycode};
    EXPECT_FALSE(IsAllowed(Shift(keycode))) << "keycode " << int{keycode};
  }
}

/// Test: A modifier usage in the keycode slot is refused.
TEST(IsAllowed, RefusesModifierUsagesAsKeycodes) {
  for (int keycode = HID_KEY_CONTROL_LEFT; keycode <= HID_KEY_GUI_RIGHT;
       ++keycode) {
    EXPECT_FALSE(IsAllowed(Base(static_cast<uint8_t>(keycode))))
        << "keycode " << keycode;
  }
}

/// Test: Each modifier other than left shift is refused on a harmless key.
TEST(IsAllowed, RefusesEachOtherModifier) {
  for (const uint8_t modifier : kOtherModifiers) {
    EXPECT_FALSE(IsAllowed(Key{modifier, HID_KEY_A}))
        << "modifier " << int{modifier};
  }
}

/// Test: Left shift doesn't excuse another modifier pressed with it.
TEST(IsAllowed, RefusesLeftShiftWithAnotherModifier) {
  for (const uint8_t modifier : kOtherModifiers) {
    const auto with_shift =
        static_cast<uint8_t>(modifier | KEYBOARD_MODIFIER_LEFTSHIFT);
    EXPECT_FALSE(IsAllowed(Key{with_shift, HID_KEY_A}))
        << "modifier " << int{with_shift};
  }
}

/// Test: The control forms of enter and tab are refused.
TEST(IsAllowed, RefusesControlEquivalentsOfEnterAndTab) {
  EXPECT_FALSE(IsAllowed(Key{KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_M}));
  EXPECT_FALSE(IsAllowed(Key{KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_J}));
  EXPECT_FALSE(IsAllowed(Key{KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_I}));
  EXPECT_FALSE(IsAllowed(Key{KEYBOARD_MODIFIER_RIGHTCTRL, HID_KEY_M}));
}

/// Test: Every modifier and keycode pair is allowed only if documented.
///
/// Sweeps all 256 modifier values against all 256 keycodes,
/// and counts the allowed pairs, so a widened range can't pass
/// by widening the expectation with it.
TEST(IsAllowed, SweepMatchesTheDocumentedList) {
  int allowed = 0;
  for (int modifier = 0; modifier < 256; ++modifier) {
    for (int keycode = 0; keycode < 256; ++keycode) {
      const Key key{static_cast<uint8_t>(modifier),
                    static_cast<uint8_t>(keycode)};
      const bool is_allowed = IsAllowed(key);
      EXPECT_EQ(is_allowed, InDocumentedList(key.modifier, key.keycode))
          << "modifier " << modifier << " keycode " << keycode;
      if (is_allowed) {
        ++allowed;
      }
    }
  }
  EXPECT_EQ(allowed, kAllowedCount);
}

/// Test: Every key the cursor model covers is one the guard allows.
TEST(IsAllowed, AllowsEveryModeledKey) {
  for (int modifier = 0; modifier < 256; ++modifier) {
    for (int keycode = 0; keycode < 256; ++keycode) {
      const Key key{static_cast<uint8_t>(modifier),
                    static_cast<uint8_t>(keycode)};
      if (GetDelta(key).has_value()) {
        EXPECT_TRUE(IsAllowed(key))
            << "modifier " << modifier << " keycode " << keycode;
      }
    }
  }
}

/// Test: Every key in every defined pattern is allowed.
TEST(IsAllowed, AllowsEveryDefinedPatternKey) {
  for (const Pattern* pattern : kDefined) {
    // Check each of the pattern's five sequences.
    for (const KeySeq* keys :
         {&pattern->clear_and_at_sensor, &pattern->a_from_sensor,
          &pattern->b_from_a, &pattern->a_from_b, &pattern->sensor_from_a}) {
      for (const Key& key : *keys) {
        EXPECT_TRUE(IsAllowed(key))
            << pattern->name << ": modifier " << int{key.modifier}
            << " keycode " << int{key.keycode};
      }
    }
  }
}
