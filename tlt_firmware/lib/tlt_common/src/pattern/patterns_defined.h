// Defined typable latency testing patterns.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT
//
// Each pattern is a constant, declared here and defined in the .cpp.
// The sketch on each shows the line on screen after each sequence,
// with the cursor and the `<CR>` that ends the line.

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERNS_DEFINED_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERNS_DEFINED_H_

#include <array>

#include "pattern/pattern.h"

namespace typing_latency_tester::patterns {

// Single-key patterns

/// hash1: simplest, one char, nothing after it.
///
/// Use: good for bar or under cursor.
///
/// Pre: assumes and adds nothing to right.
///
/// '|<CR>'   -- Assumed start of cursor and sensor, in line area used
/// '|<CR>'   Clear and at sensor (noop) - from initial
/// '|<CR>'   A - from sensor
/// '#|<CR>'  B - from A
/// '|<CR>'   A - from B
/// '|<CR>'   sensor - from A finishing
extern const Pattern kHash1;

/// backspace1: delete one character the pattern places under the sensor.
///
/// Use: inverts the brightness change of hash1.
///
/// Pre: assumes and adds nothing to right.
///
/// '▏<CR>'   -- Assumed start of cursor and sensor, in line area
/// '▏<CR>'   Clear and at sensor  - from initial (noop)
/// '#▏<CR>'  A - from sensor
/// '▏<CR>'   B - from A
/// '#▏<CR>'  A - from B
/// '▏<CR>'   sensor - from A finishing
extern const Pattern kBackspace1;

/// space1: simplest, one char, nothing after it.
///
/// Use: good for solid block cursor.
///
/// Pre: assumes and adds nothing to right.
///
/// '█<CR>'   -- Assumed start of cursor and sensor, in line area used
/// '█<CR>'   Clear and at sensor (noop) - from initial
/// '█<CR>'   A - from sensor
/// ' █<CR>'  B - from A
/// '█<CR>'   A - from B
/// '█<CR>'   sensor - from A finishing
extern const Pattern kSpace1;

// Multi-key patterns

/// hash3: simple, a few chars, nothing after it.
///
/// Use: good for bar or under cursor.
///
/// Pre: assumes and adds nothing to right.
///
/// '..|<CR>'    -- Assumed start of cursor and sensor, in line area used
/// '  |<CR>'    Clear and at sensor - from initial
/// '|<CR>'      A - from sensor
/// ' ###|<CR>'  B - from A
/// '|<CR>'      A - from B
/// '  |<CR>'    sensor -  from A finishing
extern const Pattern kHash3;

/// backspace3: delete three characters the pattern places under the sensor.
///
/// Use: inverts the brightness change of hash3.
///
/// Pre: assumes and adds nothing to right.
///
/// '.▏<CR>'     -- Assumed start of cursor and sensor, in line area
/// ' ▏<CR>'     Clear and at sensor  - from initial
/// '###▏<CR>'   A - from sensor
/// '▏<CR>'      B - from A
/// '###▏<CR>'   A - from B
/// ' ▏<CR>'     sensor - from A finishing
extern const Pattern kBackspace3;

/// space3: simple, nothing after it.
///
/// Use: good for solid block cursor.
///
/// Pre: assumes and adds nothing to right.
///
/// 'x█<CR>'   -- Assumed start of cursor and sensor, in line area used
/// ' █<CR>'   Clear and at sensor  - from initial
/// ' █<CR>'   A - from sensor  (noop)
/// '   █<CR>' B - from A
/// ' █<CR>'   A - from B
/// ' █<CR>'   sensor - from A finishing
extern const Pattern kSpace3;

/// drag3: Drag block characters in front of sensor by deleting.
///
/// Use: highest contrast for pipe or bar cursor.
///
/// Pre: assumes we manually added some block chars past the cursor.
///
/// 'xxx_ ███<CR>'   -- Assumed start of cursor and sensor, in line area
/// '   _ ███<CR>'   Clear and at sensor  - from initial
/// '   _ ███<CR>'   A - from sensor (noop)
/// '_ ███<CR>'      B - from A
/// '   _ ███<CR>'   A - from B
/// '   _ ███<CR>'   sensor - from A finishing (noop)
extern const Pattern kDrag3;

/// Every defined pattern, for checks that cover them all.
inline constexpr std::array kDefined{
    // Single-key patterns
    &kHash1,       //
    &kBackspace1,  //
    &kSpace1,      //
    // Multi-key patterns
    &kHash3,       //
    &kBackspace3,  //
    &kSpace3,      //
    &kDrag3,       //
};

}  // namespace typing_latency_tester::patterns

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_PATTERNS_DEFINED_H_
