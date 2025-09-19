#include "pattern.h"

#include <Arduino.h>
#include <Keyboard.h> // Arduino HID lib with Keyboard

// PatternHash
//
// ```
// afooXbarz              original with cursor and sensor on X or just before
// a.      fooXbarz       post PreClear with cursor as . on a space character
// a ##### .      fooXbar post Send and measure
// a.      fooXbarz       post Clear and measure
// a   .   fooXbarz       post RestoreCursor
// ```
void PatternHash::PrePositionCursor() const {
  // Move to pattern window's left edge, fill with spaces, return to left edge
  for (int i = 0; i < 3; ++i) {
    Keyboard.write(KEY_LEFT_ARROW);
  }
  for (int i = 0; i < 7; ++i) {
    Keyboard.write(' ');
  }
  for (int i = 0; i < 7; ++i) {
    Keyboard.write(KEY_LEFT_ARROW);
  }
}
void PatternHash::CreateA() const { Keyboard.print(" ##### "); }
void PatternHash::CreateB() const {
  for (int i = 0; i < 7; ++i) {
    Keyboard.write(KEY_BACKSPACE);
  }
}
void PatternHash::RestoreCursor() const {
  for (int i = 0; i < 3; ++i) {
    Keyboard.write(KEY_RIGHT_ARROW);
  }
}
