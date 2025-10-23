// Map from key to cursor motion for each key we expect
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_PATTERN_KEY_H_
#define TYPING_LATENCY_SRC_PATTERN_KEY_H_

#include <vector>

#include "../system/expected.h"

namespace typing_latency_tester {

/// HID keys to be typed, such as 'c', KEY_BACKSPACE, or KEY_LEFT_ARROW.
// An `unsigned int` is what Arduino Print, Serial, and Keyboard.write take,
// so this seems natural.
// Keyboards don't have capital letters, but Keyboard.write accepts them.
using Key = unsigned int;
/// Sequence of keys. (Vector for ease of creation. Likely const static anyway.)
using Keys = std::vector<Key>;

/// Return the cursor position change from typing key(s): -n, 0, n.
//
// For a simple model of the screen and a simple subset of Keys.
//
// The goal is to know how the cursor position has changed,
// for consistency checks of repeatable pattern application.
// The goal doesn't include modeling the new text on screen.
//
// We only model these keys and the cursor motions they create.
//  -   All printable characters ('_' to '~'), +1
//  -   Left arrow, -1
//  -   Backspace, -1
//  -   Delete, 0
//  -   Right arrow, +1
//
// No other keys are modeled, including up/down, tab, shift, and escape.
// Shifted letters get handled by Arduino by giving it a capital character.
namespace key {

/// Get one Key's cursor position delta.
our::expected<int, bool> GetDelta(Key key);

/// Get sequence of Keys' cursor position delta.
our::expected<int, bool> GetDelta(const Keys& keys);

}  // namespace key
}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_PATTERN_KEY_H_
