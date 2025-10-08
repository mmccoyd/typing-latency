// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "pattern_list.h"

#include <Keyboard.h>

#include <algorithm>
#include <vector>

#include "pattern.h"

namespace typing_latency_tester {

// Pattern definitions, still to be validated.
const std::vector<Pattern> pattern_candidates = {
    // Perf: This could be an array, but vector is easier to update.

    // hash1: simple, one char, nothing after it
    // pre: assumes and adds nothing to right
    // ' |<CR>'   -- Assumed cursor and sensor start, in line area used
    // ' |<CR>'   Centered and clear (noop) - from initial
    // ' #|<CR>'  B - from centered
    // ' |<CR>'   A - from B  - the inner loop
    // ' #|<CR>'  B - from A  - the inner loop
    // ' |<CR>'   centered -  from B finishing
    Pattern{"hash1",                          //
            "good for bar or under cursor.",  //
            {},                               // clear and center
            {'#'},                            // B from centered
            {KEY_BACKSPACE},                  // A from B
            {'#'},                            // B from A
            {KEY_BACKSPACE}},                 // center from B
    // space1: simple, one char, nothing after it
    // pre: assumes and adds nothing to right
    // ' █<CR>'   -- Assumed cursor and sensor start, in line area used
    // ' █<CR>'   Centered and clear (noop) - from initial
    // '  █<CR>'  B - from centered
    // ' █<CR>'   A - from B  - the inner loop
    // '  █<CR>'  B - from A  - the inner loop
    // ' █<CR>'   centered -  from B finishing
    Pattern{"space1",                        //
            "good for solid block cursor.",  //
            {},                              // clear and center
            {' '},                           // B from centered
            {KEY_BACKSPACE},                 // A from B
            {' '},                           // B from A
            {KEY_BACKSPACE}},                // center from B
    // Test of Pattern List rejecting and logging to serial
    Pattern{"deliberately_bad_key",  //
            "test pattern",          //
            {KEY_UP_ARROW},          // clear and center
            {' '},                   // B from centered
            {KEY_BACKSPACE},         // A from B
            {' '},                   // B from A
            {KEY_BACKSPACE}},        // center from B
    // Test of Pattern List rejecting and logging to serial
    Pattern{"deliberately_bad_clear",   //
            "test pattern",             //
            {' ', ' '},                 // clear and center
            {' '},                      // B from centered
            {KEY_BACKSPACE},            // A from B
            {' '},                      // B from A
            {KEY_BACKSPACE}},           // center from B
    Pattern{"deliberately_bad_center",  //
            "test pattern",             //
            {},                         // clear and center
            {' ', ' '},                 // B from centered
            {KEY_BACKSPACE},            // A from B
            {' '},                      // B from A
            {KEY_BACKSPACE}},           // center from B

    // hash3: A: " ###| " B: "| ### "
    // auto hash3 = PatternTwo(
    //     {' ', ' ', ' ', KEY_LEFT_ARROW, KEY_LEFT_ARROW, KEY_BACKSPACE,}, //
    //     clear
    // {'
};

void PatternList::setup() {
  std::copy_if(pattern_candidates.begin(), pattern_candidates.end(),
               std::back_inserter(patterns_),
               [](const Pattern& p) { return p.Validate(true); });
  current_ = !patterns_.empty() ? 0 : -1;
}

}  // namespace typing_latency_tester
