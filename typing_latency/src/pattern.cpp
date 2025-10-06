//
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "pattern.h"

#include <Arduino.h>
#include <Keyboard.h>  // Arduino HID lib with Keyboard

namespace typing_latency_tester {

// PatternHash
//
// ```
// afooXbarz              original with cursor and sensor on X or just before
// a.      fooXbarz       post PrePosition with cursor as . on a space character
// a ##### .      fooXbar post CreateA and measure
// a.      fooXbarz       post CreateB and measure
// a   .   fooXbarz       post Restore
// ```
void PatternHash::PrePosition() const {
  // Move to pattern window's left edge, fill with spaces, return to left edge
  for (auto i = 0; i < 3; ++i) {
    Keyboard.write(KEY_LEFT_ARROW);
  }
  for (auto i = 0; i < 7; ++i) {
    Keyboard.write(' ');
  }
  for (auto i = 0; i < 7; ++i) {
    Keyboard.write(KEY_LEFT_ARROW);
  }
}
void PatternHash::CreateA() const { Keyboard.print(" ##### "); }
void PatternHash::CreateB() const {
  for (auto i = 0; i < 7; ++i) {
    Keyboard.write(KEY_BACKSPACE);
  }
}
void PatternHash::Restore() const {
  for (auto i = 0; i < 3; ++i) {
    Keyboard.write(KEY_RIGHT_ARROW);
  }
}

// PatternBlock
//
// ```
// afooXbarz              original with cursor and sensor on X or just before
// a       .   fooXbarz   post PrePosition with cursor as . on a space
// a   .   fooXbar     post A
// a       .   fooXbarz       post B
// a   .   fooXbarz       post Restore
// ```
void PatternBlock::PrePosition() const {  // Clear window. Sit at right edge
  for (int i = 0; i < 3; ++i) {           // Arrow to left window edge
    Keyboard.write(KEY_LEFT_ARROW);
  }
  for (int i = 0; i < 10; ++i) {  // Add window + 1/2 window spaces
    Keyboard.write(' ');
  }
  for (int i = 0; i < 3; ++i) {  // Move to right edge of window
    Keyboard.write(KEY_LEFT_ARROW);
  }
}
void PatternBlock::CreateA() const {  // Put block cursor in middle
  for (int i = 0; i < 4; ++i) {       // Delete spaces to middle
    Keyboard.write(KEY_BACKSPACE);
  }
}
void PatternBlock::CreateB() const {  // Put block cursor at end out of way
  for (int i = 0; i < 4; ++i) {       // Add spaces to leave
    Keyboard.write(' ');
  }
}
void PatternBlock::Restore() const {  // Put cursor in middle
  for (int i = 0; i < 4; ++i) {
    Keyboard.write(KEY_BACKSPACE);
  }
}

// PatternUnder
//
// ```
//   _       original with cursor and sensor on X or just before
//   _       post PrePosition with cursor as . on a space
//   #_      post A
//   _       post B
//   _       post Restore
// ```
void PatternUnder::PrePosition() const {  // Do nothing
}
void PatternUnder::CreateA() const {  // Write big char
  Keyboard.write('M');
}
void PatternUnder::CreateB() const {  // Erase
  Keyboard.write(KEY_BACKSPACE);
}
void PatternUnder::Restore() const {  // Do nothing
}

// PatternHash3
//
// ```
//   _       original with cursor and sensor on X or just before
// _         post PrePosition with cursor as . on a space
//  ###_     post A
// _         post B
//   _       post Restore
// ```
void PatternHash3::PrePosition() const {  // Delete left
  for (int i = 0; i < 2; ++i) {
    Keyboard.write(KEY_BACKSPACE);
  }
}
void PatternHash3::CreateA() const {  // Write space and three big char
  Keyboard.print(" ###");
}
void PatternHash3::CreateB() const {  // Erase
  for (int i = 0; i < 4; ++i) {
    Keyboard.write(KEY_BACKSPACE);
  }
}
void PatternHash3::Restore() const {  // Space over two
  for (int i = 0; i < 2; ++i) {
    Keyboard.write(' ');
  }
}
}  // namespace typing_latency_tester
