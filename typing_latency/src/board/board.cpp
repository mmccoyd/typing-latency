// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "board.h"

#include <Arduino.h>  // The Arduino, that we wrap
#include <Keyboard.h>

namespace typing_latency_tester {
namespace impl {

// Pins

int Board::analogRead(uint8_t pin) { return ::analogRead(pin); }

// Timing

Microseconds Board::micros() { return Microseconds(::micros()); }
Milliseconds Board::millis() { return Milliseconds(::millis()); }
void Board::delayMicroseconds(Microseconds us) {
  ::delayMicroseconds(us.count());
}
void Board::delay(Milliseconds ms) { ::delay(ms.count()); }

// Serial

size_t Board::print(int32_t val) { return ::Serial.print(val); }
size_t Board::print(const char* characters) {
  return ::Serial.print(characters);
}

size_t Board::println() { return ::Serial.println(); }
size_t Board::println(int32_t val) { return ::Serial.println(val); }
size_t Board::println(const char* characters) {
  return ::Serial.println(characters);
}

size_t Board::write(char character) { return ::Serial.write(character); }

// Keyboard

size_t Board::type(int32_t val) { return ::Keyboard.print(val); }
size_t Board::type(const char* characters) {
  return ::Keyboard.print(characters);
}

size_t Board::typeln() { return ::Keyboard.println(); }
size_t Board::typeln(int32_t val) { return ::Keyboard.println(val); }
size_t Board::typeln(const char* characters) {
  return ::Keyboard.println(characters);
}

size_t Board::typechar(char character) { return ::Keyboard.write(character); }

}  // namespace impl

// Instance
impl::Board board;

}  // namespace typing_latency_tester
