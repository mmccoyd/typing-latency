// Lookup map of cursor motion for each key we expect
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_PATT2_H_
#define TYPING_LATENCY_SRC_PATT2_H_

#include <algorithm>
#include <array>
#include <map>
#include <vector>

#include "tl/expected.hpp"

// HID keys to be typed, such as 'c', KEY_BACKSPACE, or KEY_LEFT_ARROW.
// An `unsigned int` is what Arduino Print, Serial, and Keyboard.write take,
// so this seems natural.
// Keyboards don't have capital letters, but Keyboard.write accepts them.
using Key = unsigned int;
using Keys = std::vector<Key>;

// Return how much typing a key changes the cursor position: -n, 0, n.
//
// For a simple model of the screen and a simple subset of Keys.
//
// The goal is to know how the cursor position has changed,
// for consistency checks of repeatable pattern application.
// It is not to create a model of the new text on screen.
//
// We only model these keys and the cursor motions they cause.
//  -   Left
//      -   Backspace, Left arrow
//  -   Stationary
//      -   Delete
//  -   Right
//      -   All the printable ('_' to '~')
//      -   Right arrow
//
// Keys not modeled include: up/down, tab, shift, esc, and other control keys.
class KeyDeltas {
 public:
  // Get one Key cursor position delta
  static tl::expected<int, bool> GetDelta(Key key);
  // Get sequence of Keys cursor position delta
  static tl::expected<int, bool> GetDelta(const Keys& keys);

 private:
  // Members to implement the lookup map
  // cppcheck-suppress unusedStructMember
  // Map of cursor motion indexed by Key
  static const std::array<int, 256> map_;
  // Sentinel for unmodeled keys
  static const int sentinel_;  // cppcheck-suppress unusedStructMember
};

// Constructs instance from Keys vector of integers for HID keys.
//
//
// Input:
//
// For each action, input to constructor is a sequence of:
//
// -    printable chars: 'a'
// -    keycode chars: KEY_BACKSPACE, KEY_RIGHT_ARROW
//
// Validator checks that the cursor gets the net change that it needs.
//
// When run, these are sent to Print.write which takes a uint_8_t,
//      an unsigned char.
//
class PatternTwo {
  static PatternTwo Create(Keys const& steps) { return PatternTwo(Keys()); }

 private:
  const Keys pre_;

  explicit PatternTwo(Keys const& pre) : pre_(pre) {}

  // Returns cursor's position change from Keys.
  static int CursorDelta(Keys keys);
};

#endif  // TYPING_LATENCY_SRC_PATT2_H_
