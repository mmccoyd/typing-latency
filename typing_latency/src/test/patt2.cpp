// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "../patt2.h"

#include <AUnit.h>
#include <Keyboard.h>  // for KEY_BACKSPACE, etc

test(keydeltas_printable) {
  assertEqual(KeyDeltas::DeltaKey('0'), 1);
  assertEqual(KeyDeltas::DeltaKey('a'), 1);
  assertEqual(KeyDeltas::DeltaKey('A'), 1);
  assertEqual(KeyDeltas::DeltaKey('%'), 1);
}

test(keydeltas_left_moving) {
  assertEqual(KeyDeltas::DeltaKey(KEY_BACKSPACE), -1);
  assertEqual(KeyDeltas::DeltaKey(KEY_LEFT_ARROW), -1);
}

test(keydeltas_not_moving) {
  // DEL deletes from its right, but doesn't move itself.
  assertEqual(KeyDeltas::DeltaKey(KEY_DELETE), 0);
}

test(keydeltas_right_moving) {
  assertEqual(KeyDeltas::DeltaKey(KEY_RIGHT_ARROW), 1);
}
