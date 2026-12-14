// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern/pattern_list.h"

#ifdef ARDUINO
#include <class/hid/hid.h>
#else
#include "extern/hid.h"
#endif

#include <array>

#include "pattern/key.h"

namespace typing_latency_tester {

namespace {

// The pattern table, in the order the Pattern button cycles through.
// A compile-time constant, so it has no initialization to order against
// its user, typing_latency_tester.
//
// The sketch above each pattern shows the line on screen after each
// sequence, with the cursor and the `<CR>` that ends the line.
constexpr std::array kPatterns = {
    // hash3: simple, a few chars, nothing after it
    // pre: assumes and adds nothing to right
    // '..|<CR>'    -- Assumed start of cursor and sensor, in line area used
    // '  |<CR>'    Clear and at sensor - from initial
    // '|<CR>'      A - from sensor
    // ' ###|<CR>'  B - from A
    // '|<CR>'      A - from B
    // '  |<CR>'    sensor -  from A finishing
    Pattern{.name = "hash3",
            .use = "good for bar or under cursor.",
            .clear_and_at_sensor = {Base(HID_KEY_BACKSPACE),
                                    Base(HID_KEY_BACKSPACE),
                                    Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)},
            .a_from_sensor = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE)},
            .b_from_a = {Base(HID_KEY_SPACE), Shift(HID_KEY_3),
                         Shift(HID_KEY_3), Shift(HID_KEY_3)},
            .a_from_b = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
                         Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE)},
            .sensor_from_a = {Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)}},

    // backspace1: delete one character the pattern places under the sensor
    // pre: assumes and adds nothing to right
    // '▏<CR>'   -- Assumed start of cursor and sensor, in line area
    // '▏<CR>'   Clear and at sensor  - from initial (noop)
    // '#▏CR>'   A - from sensor
    // '▏<CR>'   B - from A
    // '#▏<CR>'  A - from B
    // '▏<CR>'   sensor - from A finishing
    Pattern{.name = "backspace1",
            .use = "inverts the brightness change of hash1.",
            .clear_and_at_sensor = {},
            .a_from_sensor = {Shift(HID_KEY_3)},
            .b_from_a = {Base(HID_KEY_BACKSPACE)},
            .a_from_b = {Shift(HID_KEY_3)},
            .sensor_from_a = {Base(HID_KEY_BACKSPACE)}},

    // backspace3: delete three characters the pattern places under the sensor
    // pre: assumes and adds nothing to right
    // '.▏<CR>'     -- Assumed start of cursor and sensor, in line area
    // ' ▏<CR>'     Clear and at sensor  - from initial
    // '###▏CR>'    A - from sensor
    // '▏<CR>'      B - from A
    // '###▏<CR>'   A - from B
    // ' ▏<CR>'     sensor - from A finishing
    Pattern{
        .name = "backspace3",
        .use = "inverts the brightness change of hash3.",
        .clear_and_at_sensor = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_SPACE)},
        .a_from_sensor = {Base(HID_KEY_BACKSPACE), Shift(HID_KEY_3),
                          Shift(HID_KEY_3), Shift(HID_KEY_3)},
        .b_from_a = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
                     Base(HID_KEY_BACKSPACE)},
        .a_from_b = {Shift(HID_KEY_3), Shift(HID_KEY_3), Shift(HID_KEY_3)},
        .sensor_from_a = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
                          Base(HID_KEY_BACKSPACE), Base(HID_KEY_SPACE)}},

    // hash1: simplest, one char, nothing after it
    // pre: assumes and adds nothing to right
    // '|<CR>'   -- Assumed start of cursor and sensor, in line area used
    // '|<CR>'   Clear and at sensor (noop) - from initial
    // '|<CR>'   A - from sensor
    // '#|<CR>'  B - from A
    // '|<CR>'   A - from B
    // '|<CR>'   sensor - from A finishing
    Pattern{.name = "hash1",
            .use = "good for bar or under cursor.",
            .clear_and_at_sensor = {},
            .a_from_sensor = {},
            .b_from_a = {Shift(HID_KEY_3)},
            .a_from_b = {Base(HID_KEY_BACKSPACE)},
            .sensor_from_a = {}},

    // space1: simplest, one char, nothing after it
    // pre: assumes and adds nothing to right
    // '█<CR>'   -- Assumed start of cursor and sensor, in line area used
    // '█<CR>'   Clear and at sensor (noop) - from initial
    // '█<CR>'   A - from sensor
    // ' █<CR>'  B - from A
    // '█<CR>'   A - from B
    // '█<CR>'   sensor - from A finishing
    Pattern{.name = "space1",
            .use = "good for solid block cursor.",
            .clear_and_at_sensor = {},
            .a_from_sensor = {},
            .b_from_a = {Base(HID_KEY_SPACE)},
            .a_from_b = {Base(HID_KEY_BACKSPACE)},
            .sensor_from_a = {}},

    // space3: simple, nothing after it
    // pre: assumes and adds nothing to right
    // 'x█<CR>'   -- Assumed start of cursor and sensor, in line area used
    // ' █<CR>'   Clear and at sensor  - from initial
    // ' █<CR>'   A - from sensor  (noop)
    // '   █<CR>' B - from A
    // ' █<CR>'   A - from B
    // ' █<CR>'   sensor - from A finishing
    Pattern{
        .name = "space3",
        .use = "good for solid block cursor.",
        .clear_and_at_sensor = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_SPACE)},
        .a_from_sensor = {},
        .b_from_a = {Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)},
        .a_from_b = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE)},
        .sensor_from_a = {}},

    // drag3: Drag block characters in front of sensor by deleting
    // pre: assumes we manually added some block chars past the cursor
    // 'xxx_ ███<CR>'   -- Assumed start of cursor and sensor, in line area
    // '   _ ███<CR>'   Clear and at sensor  - from initial
    // '   _ ███<CR>'   A - from sensor (noop)
    // '_ ███<CR>'      B - from A
    // '   _ ███<CR>'   A - from B
    // '   _ ███<CR>'   sensor - from A finishing (noop)
    Pattern{
        .name = "drag3",
        .use = "highest contrast for pipe or bar cursor.",
        .clear_and_at_sensor = {Base(HID_KEY_BACKSPACE),
                                Base(HID_KEY_BACKSPACE),
                                Base(HID_KEY_BACKSPACE), Base(HID_KEY_SPACE),
                                Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)},
        .a_from_sensor = {},
        .b_from_a = {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
                     Base(HID_KEY_BACKSPACE)},
        .a_from_b = {Base(HID_KEY_SPACE), Base(HID_KEY_SPACE),
                     Base(HID_KEY_SPACE)},
        .sensor_from_a = {}},
};

// Compile-time guarantee: there is at least one pattern in the pattern list.
// So runtime empty-list guards aren't needed in Current()/Next().
static_assert(!kPatterns.empty(), "Pattern list must not be empty");

}  // namespace

const Pattern& PatternList::Current() const { return kPatterns[current_]; }

const Pattern& PatternList::Next() {
  // Advance to next, wrapping at the end.
  current_ = (current_ + 1) % kPatterns.size();
  return Current();
}

}  // namespace typing_latency_tester
