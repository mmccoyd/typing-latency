// Lookup map of cursor motion for each key we expect
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_UTIL_KEY_DELTA_H_
#define TYPING_LATENCY_SRC_UTIL_KEY_DELTA_H_

#include <array>
#include <vector>

#include "../system/expected.h"

namespace typing_latency_tester {

// HID keys to be typed, such as 'c', KEY_BACKSPACE, or KEY_LEFT_ARROW.
// An `unsigned int` is what Arduino Print, Serial, and Keyboard.write take,
// so this seems natural.
// Keyboards don't have capital letters, but Keyboard.write accepts them.
using Key = unsigned int;
// Sequence of keys
using Keys = std::vector<Key>;

// Return the cursor position change from typing key(s): -n, 0, n.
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
//      -   Right arrow
//      -   All the printable characters ('_' to '~')
//
// Keys not modeled include: up/down, tab, shift, esc, and other control keys.
namespace key_delta {

// Get one Key cursor position delta
our::expected<int, bool> GetDelta(Key key);

// Get sequence of Keys cursor position delta
our::expected<int, bool> GetDelta(const Keys& keys);

}  // namespace key_delta
}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_UTIL_KEY_DELTA_H_
