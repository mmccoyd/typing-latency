// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "pattern_list.h"

#include <Keyboard.h>

#include <algorithm>
#include <vector>

#include "pattern.h"

namespace typing_latency_tester {

// Pattern definitions, unvalidated.
const std::vector<Pattern> pattern_candidates = {
    // Perf: This could be an array, but a vector is easier to maintain.

    // hash3: simple, a few chars, nothing after it
    // pre: assumes and adds nothing to right
    // '..|<CR>'    -- Assumed start of cursor and sensor, in line area used
    // '  |<CR>'    Clear and at sensor - from initial
    // '|<CR>'      A - from sensor
    // ' ###|<CR>'  B - from A
    // '|<CR>'      A - from B
    // '  |<CR>'    sensor -  from A finishing
    Pattern{"hash3",                                   //
            "good for bar or under cursor.",           //
            {KEY_BACKSPACE, KEY_BACKSPACE, ' ', ' '},  // clear and at sensor
            {KEY_BACKSPACE, KEY_BACKSPACE},            // A from sensor
            {' ', '#', '#', '#'},                      // B from A
            {
                KEY_BACKSPACE,
                KEY_BACKSPACE,
                KEY_BACKSPACE,
                KEY_BACKSPACE,
            },            // A from B
            {' ', ' '}},  // sensor from A

    // hash1: simplest, one char, nothing after it
    // pre: assumes and adds nothing to right
    // '|<CR>'   -- Assumed start of cursor and sensor, in line area used
    // '|<CR>'   Clear and at sensor (noop) - from initial
    // '|<CR>'   A - from sensor
    // '#|<CR>'  B - from A
    // '|<CR>'   A - from B
    // '|<CR>'   sensor - from A finishing
    Pattern{"hash1",                          //
            "good for bar or under cursor.",  //
            {},                               // clear and at sensor
            {},                               // A from sensor
            {'#'},                            // B from A
            {KEY_BACKSPACE},                  // A from B
            {}},                              // sensor from A

    // space1: simplest, one char, nothing after it
    // pre: assumes and adds nothing to right
    // '█<CR>'   -- Assumed start of cursor and sensor, in line area used
    // '█<CR>'   Clear and at sensor (noop) - from initial
    // '█<CR>'   A - from sensor
    // ' █<CR>'  B - from A
    // '█<CR>'   A - from B
    // '█<CR>'   sensor - from A finishing
    Pattern{"space1",                        //
            "good for solid block cursor.",  //
            {},                              // clear and at sensor
            {},                              // A from sensor
            {' '},                           // B from A
            {KEY_BACKSPACE},                 // A from B
            {}},                             // sensor from A

    // space2: simple, nothing after it
    // pre: assumes and adds nothing to right
    // '█<CR>'   -- Assumed start of cursor and sensor, in line area used
    // '█<CR>'   Clear and at sensor (noop) - from initial
    // '█<CR>'   A - from sensor
    // '  █<CR>' B - from A
    // '█<CR>'   A - from B
    // '█<CR>'   sensor - from A finishing
    Pattern{"space2",                        //
            "good for solid block cursor.",  //
            {},                              // clear and at sensor
            {},                              // A from sensor
            {' ', ' '},                      // B from A
            {KEY_BACKSPACE, KEY_BACKSPACE},  // A from B
            {}},                             // sensor from A
};

void PatternList::setup() {
  // Put valid patterns in our list
  std::copy_if(pattern_candidates.begin(), pattern_candidates.end(),
               std::back_inserter(patterns_),
               [](const Pattern& p) { return p.Validate(true); });
  current_ = !patterns_.empty() ? 0 : -1;
}

our::expected<Pattern, bool> PatternList::Next() {
  // Advance to next
  if (!patterns_.empty()) {
    current_ = (current_ + 1) % patterns_.size();
  }
  // Tell user what the new one is
  auto new_pattern = Current();
  if (new_pattern) {
    Keyboard.print("Pattern '");
    Keyboard.print((*new_pattern).Name());
    Keyboard.println("' selected.");
  }
  return new_pattern;
}

}  // namespace typing_latency_tester
