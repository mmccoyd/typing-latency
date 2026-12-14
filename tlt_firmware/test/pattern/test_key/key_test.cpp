// Test key::IsBlocked: the send guard on keycodes and modifiers
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern/key.h"

#include <gtest/gtest.h>

#include <array>
#include <cstdint>
#include <string>

#include "extern/hid.h"
#include "pattern/key_seq.h"
#include "pattern/pattern.h"
#include "pattern/pattern_list.h"

using typing_latency_tester::Base;
using typing_latency_tester::Key;
using typing_latency_tester::KeySeq;
using typing_latency_tester::Pattern;
using typing_latency_tester::PatternList;
using typing_latency_tester::Shift;
using typing_latency_tester::key::IsBlocked;

// The three enter usage IDs and tab, the keycodes the tester never sends.
constexpr std::array<uint8_t, 4> kBlockedKeycodes = {
    HID_KEY_ENTER, HID_KEY_KEYPAD_ENTER, HID_KEY_RETURN, HID_KEY_TAB};

// Every modifier bit except left shift, the only one the tester sends.
constexpr std::array<uint8_t, 7> kBlockedModifiers = {
    KEYBOARD_MODIFIER_LEFTCTRL,   KEYBOARD_MODIFIER_LEFTALT,
    KEYBOARD_MODIFIER_LEFTGUI,    KEYBOARD_MODIFIER_RIGHTCTRL,
    KEYBOARD_MODIFIER_RIGHTSHIFT, KEYBOARD_MODIFIER_RIGHTALT,
    KEYBOARD_MODIFIER_RIGHTGUI};

// A Key is built at compile time, as the pattern definitions need.
static_assert(Shift(HID_KEY_3).modifier ==
              typing_latency_tester::key::kLeftShift);
static_assert(Base(HID_KEY_3).modifier == 0);

/// Test: Plain and left-shifted ordinary keys pass the guard.
TEST(IsBlocked, AllowsBaseAndLeftShift) {
  EXPECT_FALSE(IsBlocked(Base(HID_KEY_A)));
  EXPECT_FALSE(IsBlocked(Shift(HID_KEY_3)));
  EXPECT_FALSE(IsBlocked(Base(HID_KEY_BACKSPACE)));
  EXPECT_FALSE(IsBlocked(Base(HID_KEY_SPACE)));
}

/// Test: Enter in its three forms and tab are blocked, shifted or not.
TEST(IsBlocked, BlocksEnterAndTab) {
  for (const uint8_t keycode : kBlockedKeycodes) {
    EXPECT_TRUE(IsBlocked(Base(keycode))) << "keycode " << int{keycode};
    EXPECT_TRUE(IsBlocked(Shift(keycode))) << "keycode " << int{keycode};
  }
}

/// Test: Each modifier other than left shift is blocked on a harmless key.
TEST(IsBlocked, BlocksEachOtherModifier) {
  for (const uint8_t modifier : kBlockedModifiers) {
    EXPECT_TRUE(IsBlocked(Key{modifier, HID_KEY_A}))
        << "modifier " << int{modifier};
  }
}

/// Test: Left shift doesn't excuse another modifier pressed with it.
TEST(IsBlocked, BlocksLeftShiftWithAnotherModifier) {
  for (const uint8_t modifier : kBlockedModifiers) {
    const auto with_shift =
        static_cast<uint8_t>(modifier | KEYBOARD_MODIFIER_LEFTSHIFT);
    EXPECT_TRUE(IsBlocked(Key{with_shift, HID_KEY_A}))
        << "modifier " << int{with_shift};
  }
}

/// Test: The control forms of enter and tab are blocked.
TEST(IsBlocked, BlocksControlEquivalentsOfEnterAndTab) {
  EXPECT_TRUE(IsBlocked(Key{KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_M}));
  EXPECT_TRUE(IsBlocked(Key{KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_J}));
  EXPECT_TRUE(IsBlocked(Key{KEYBOARD_MODIFIER_LEFTCTRL, HID_KEY_I}));
  EXPECT_TRUE(IsBlocked(Key{KEYBOARD_MODIFIER_RIGHTCTRL, HID_KEY_M}));
}

/// Test: No key in any shipped pattern is blocked.
TEST(IsBlocked, AllowsEveryShippedPatternKey) {
  PatternList patterns;
  const std::string first_name = patterns.Current().name;
  const Pattern* pattern = &patterns.Current();

  // Walk the list once, until Next() wraps back to the first pattern.
  do {
    for (const KeySeq* keys :
         {&pattern->clear_and_at_sensor, &pattern->a_from_sensor,
          &pattern->b_from_a, &pattern->a_from_b, &pattern->sensor_from_a}) {
      for (const Key& key : *keys) {
        EXPECT_FALSE(IsBlocked(key))
            << pattern->name << ": modifier " << int{key.modifier}
            << " keycode " << int{key.keycode};
      }
    }
    pattern = &patterns.Next();
  } while (pattern->name != first_name);
}
