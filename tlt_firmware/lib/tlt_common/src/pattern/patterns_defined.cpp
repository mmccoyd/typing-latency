// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern/patterns_defined.h"

#ifdef ARDUINO
#include <class/hid/hid.h>
#else
#include "extern/hid.h"
#endif

#include "pattern/key.h"

namespace typing_latency_tester::patterns {

// The key sequences of each pattern.
// Compile-time constants, so they have no initialization to order
// against their users.
// The sketch each one's sequences follow is on its declaration.

// Single-key patterns

constexpr Pattern kHash1{
    .name = "hash1",
    .use = "good for bar or under cursor.",
    .clear_and_at_sensor = {},
    .a_from_sensor = {},
    .b_from_a = {Shift(HID_KEY_3)},
    .a_from_b = {Base(HID_KEY_BACKSPACE)},
    .sensor_from_a = {},
};

constexpr Pattern kBackspace1{
    .name = "backspace1",
    .use = "inverts the brightness change of hash1.",
    .clear_and_at_sensor = {},
    .a_from_sensor = {Shift(HID_KEY_3)},
    .b_from_a = {Base(HID_KEY_BACKSPACE)},
    .a_from_b = {Shift(HID_KEY_3)},
    .sensor_from_a = {Base(HID_KEY_BACKSPACE)},
};

constexpr Pattern kSpace1{
    .name = "space1",
    .use = "good for solid block cursor.",
    .clear_and_at_sensor = {},
    .a_from_sensor = {},
    .b_from_a = {Base(HID_KEY_SPACE)},
    .a_from_b = {Base(HID_KEY_BACKSPACE)},
    .sensor_from_a = {},
};

// Multi-key patterns

constexpr Pattern kHash3{
    .name = "hash3",
    .use = "good for bar or under cursor.",
    .clear_and_at_sensor = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
                            Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)},
    .a_from_sensor = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE)},
    .b_from_a = {Base(HID_KEY_SPACE), Shift(HID_KEY_3), Shift(HID_KEY_3),
                 Shift(HID_KEY_3)},
    .a_from_b = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
                 Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE)},
    .sensor_from_a = {Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)},
};

constexpr Pattern kBackspace3{
    .name = "backspace3",
    .use = "inverts the brightness change of hash3.",
    .clear_and_at_sensor = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_SPACE)},
    .a_from_sensor = {Base(HID_KEY_BACKSPACE), Shift(HID_KEY_3),
                      Shift(HID_KEY_3), Shift(HID_KEY_3)},
    .b_from_a = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
                 Base(HID_KEY_BACKSPACE)},
    .a_from_b = {Shift(HID_KEY_3), Shift(HID_KEY_3), Shift(HID_KEY_3)},
    .sensor_from_a = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
                      Base(HID_KEY_BACKSPACE), Base(HID_KEY_SPACE)},
};

constexpr Pattern kSpace3{
    .name = "space3",
    .use = "good for solid block cursor.",
    .clear_and_at_sensor = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_SPACE)},
    .a_from_sensor = {},
    .b_from_a = {Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)},
    .a_from_b = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE)},
    .sensor_from_a = {},
};

constexpr Pattern kDrag3{
    .name = "drag3",
    .use = "highest contrast for pipe or bar cursor.",
    .clear_and_at_sensor = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
                            Base(HID_KEY_BACKSPACE), Base(HID_KEY_SPACE),
                            Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)},
    .a_from_sensor = {},
    .b_from_a = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
                 Base(HID_KEY_BACKSPACE)},
    .a_from_b = {Base(HID_KEY_SPACE), Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)},
    .sensor_from_a = {},
};

}  // namespace typing_latency_tester::patterns
