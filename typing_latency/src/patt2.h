//
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_PATT2_H_
#define TYPING_LATENCY_SRC_PATT2_H_

#include <algorithm>
#include <array>
#include <map>
#include <vector>

// #include <Keyboard.h>

// HID keys to be typed, such as 'c', KEY_BACKSPACE, or KEY_LEFT_ARROW.
// An `unsigned int` is what Arduino Print, Serial, and Keyboard.write take,
// so this seems natural.
// Keyboards don't have capital letters, but Keyboard.write accepts them.
using Key = unsigned int;
using Keys = std::vector<Key>;

// Return how much typing a key changes the cursor position: -n, 0, n.
//
// For a simple model of the screen and a simple subset of Keys.
// Leave as not modeled: up/down, tab, shift, and other control keys.
class KeyDeltas {
 public:
  // Get cursor position delta for one Key
  static int DeltaKey(Key key);

 private:
  static const std::array<int, 256> map_;
  static const int sentinel_;
  static const Keys move_left_one_;
  static const Keys move_right_one_;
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
