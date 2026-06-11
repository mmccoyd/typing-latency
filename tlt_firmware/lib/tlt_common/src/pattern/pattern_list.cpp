// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pattern_list.h"

#ifdef ARDUINO
#include <class/hid/hid.h>
#else
#include "extern/hid.h"
#endif

#include <array>
#include <tuple>
#include <type_traits>

#include "key.h"

namespace typing_latency_tester {

namespace {

// Pattern table. Non-empty array, asserted at compile time.
// Wrapped in a function returning a reference to a function-local
// static so initialization happens on first use rather than
// at namespace-scope static-init time.
// Doing as a file-scope vector would gamble on which translation unit,
// this or its user (typing_latency_tester), runs first.
//
// std::array with CTAD deduces the size from the initializer list,
// so static_assert below can read it from the type.
inline const auto& Patterns() {
  static const std::array kPatterns = {
      // hash3: simple, a few chars, nothing after it
      // pre: assumes and adds nothing to right
      // '..|<CR>'    -- Assumed start of cursor and sensor, in line
      // area used '  |<CR>'    Clear and at sensor - from initial
      // '|<CR>'      A - from sensor
      // ' ###|<CR>'  B - from A
      // '|<CR>'      A - from B
      // '  |<CR>'    sensor -  from A finishing
      Pattern{
          "hash3",                          //
          "good for bar or under cursor.",  //
          {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
           Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)},  // clear and at sensor
          {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE)},  // A from sensor
          {Base(HID_KEY_SPACE), Shift(HID_KEY_3), Shift(HID_KEY_3),
           Shift(HID_KEY_3)},  // B from A
          {
              Base(HID_KEY_BACKSPACE),
              Base(HID_KEY_BACKSPACE),
              Base(HID_KEY_BACKSPACE),
              Base(HID_KEY_BACKSPACE),
          },                                            // A from B
          {Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)}},  // sensor from A

      // backspace1: delete one character the pattern places under the sensor
      // pre: assumes and adds nothing to right
      // '▏<CR>'   -- Assumed start of cursor and sensor, in line area
      // '▏<CR>'   Clear and at sensor  - from initial (noop)
      // '#▏CR>'   A - from sensor
      // '▏<CR>'   B - from A
      // '#▏<CR>'  A - from B
      // '▏<CR>'   sensor - from A finishing
      Pattern{"backspace1",                               //
              "inverts the brightness change of hash1.",  //
              {},                                         // clear and at sensor
              {Shift(HID_KEY_3)},                         // A from sensor
              {Base(HID_KEY_BACKSPACE)},                  // B from A
              {Shift(HID_KEY_3)},                         // A from B
              {Base(HID_KEY_BACKSPACE)}},                 // sensor from A

      // backspace3: delete three characters the pattern places under the sensor
      // pre: assumes and adds nothing to right
      // '.▏<CR>'     -- Assumed start of cursor and sensor, in line area
      // ' ▏<CR>'     Clear and at sensor  - from initial
      // '###▏CR>'    A - from sensor
      // '▏<CR>'      B - from A
      // '###▏<CR>'   A - from B
      // ' ▏<CR>'     sensor - from A finishing
      Pattern{
          "backspace3",                               //
          "inverts the brightness change of hash3.",  //
          {Base(HID_KEY_BACKSPACE),
           Base(HID_KEY_SPACE)},  // clear and at sensor
          {Base(HID_KEY_BACKSPACE), Shift(HID_KEY_3), Shift(HID_KEY_3),
           Shift(HID_KEY_3)},  // A from sensor
          {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
           Base(HID_KEY_BACKSPACE)},                               // B from A
          {Shift(HID_KEY_3), Shift(HID_KEY_3), Shift(HID_KEY_3)},  // A from B
          {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
           Base(HID_KEY_BACKSPACE), Base(HID_KEY_SPACE)}},  // sensor from A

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
              {Shift(HID_KEY_3)},               // B from A
              {Base(HID_KEY_BACKSPACE)},        // A from B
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
              {Base(HID_KEY_SPACE)},           // B from A
              {Base(HID_KEY_BACKSPACE)},       // A from B
              {}},                             // sensor from A

      // space3: simple, nothing after it
      // pre: assumes and adds nothing to right
      // 'x█<CR>'   -- Assumed start of cursor and sensor, in line area used
      // ' █<CR>'   Clear and at sensor  - from initial
      // ' █<CR>'   A - from sensor  (noop)
      // '   █<CR>' B - from A
      // ' █<CR>'   A - from B
      // ' █<CR>'   sensor - from A finishing
      Pattern{"space3",                        //
              "good for solid block cursor.",  //
              {Base(HID_KEY_BACKSPACE),
               Base(HID_KEY_SPACE)},  // clear and at sensor
              {},                     // A from sensor
              {Base(HID_KEY_SPACE), Base(HID_KEY_SPACE)},          // B from A
              {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE)},  // A from B
              {}},  // sensor from A

      // drag3: Drag block characters in front of sensor by deleting
      // pre: assumes we manually added some block chars past the cursor
      // 'xxx_ ███<CR>'   -- Assumed start of cursor and sensor, in line
      // area '   _ ███<CR>'   Clear and at sensor  - from initial '   _
      // ███<CR>'   A - from sensor (noop)
      // '_ ███<CR>'      B - from A
      // '   _ ███<CR>'   A - from B
      // '   _ ███<CR>'   sensor - from A finishing (noop)
      Pattern{
          "drag3",                                     //
          "highest contrast for pipe or bar cursor.",  //
          {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
           Base(HID_KEY_BACKSPACE), Base(HID_KEY_SPACE), Base(HID_KEY_SPACE),
           Base(HID_KEY_SPACE)},  // clear and at sensor
          {},                     // A from sensor
          {Base(HID_KEY_BACKSPACE), Base(HID_KEY_BACKSPACE),
           Base(HID_KEY_BACKSPACE)},  // B from A
          {Base(HID_KEY_SPACE), Base(HID_KEY_SPACE),
           Base(HID_KEY_SPACE)},  // A from B
          {}},                    // sensor from A
  };
  return kPatterns;
}

// Compile-time guarantee: there is at least one pattern in the pattern list.
// So runtime empty-list guards aren't needed in Current()/Next().
// They return tl::expected only because callers haven't been migrated off the
// API yet.
static_assert(std::tuple_size_v<std::remove_reference_t<decltype(Patterns())>> >
                  0,
              "Pattern list must not be empty");

}  // namespace

tl::expected<Pattern, bool> PatternList::Current() const {
  return Patterns()[current_];
}

tl::expected<Pattern, bool> PatternList::Next() {
  // Advance to next, wrapping at the end.
  current_ = (current_ + 1) % Patterns().size();
  return Current();
}

}  // namespace typing_latency_tester
