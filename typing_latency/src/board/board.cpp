// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "board.h"

#include <Arduino.h>  // The Arduino, that we wrap
#include <Keyboard.h>

// Include <Adafruit_NeoPixel.h> on AdaFruit cores that provide it
#if defined(ADAFRUIT_QTPY_M0)
#include <Adafruit_NeoPixel.h>
#define ADAFRUIT_HAS_NEOPIXEL
#endif  // has include Adafruit_NeoPixel.h

namespace typing_latency_tester {
namespace impl {

namespace {
// Our RGB LED (strand with 1 pixel)
#ifdef ADAFRUIT_HAS_NEOPIXEL
Adafruit_NeoPixel pixels(1, PIN_NEOPIXEL);
#endif
}  // namespace

// Setup

bool Board::setup() {
#ifdef ADAFRUIT_HAS_NEOPIXEL
  return pixels.begin();  // initialize the pixel
#endif
  return true;
}

// LED

void Board::Color(uint32_t color) {
#ifdef ADAFRUIT_HAS_NEOPIXEL
  pixels.setPixelColor(0, color);
  pixels.show();
#endif
}

// Pins

int Board::analogRead() { return ::analogRead(sensor_pin_); }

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

// Keyboard timing tests

size_t Board::pressEsc() { return ::Keyboard.press(KEY_ESC); }
size_t Board::releaseEsc() { return ::Keyboard.release(KEY_ESC); }
size_t Board::printEsc() { return ::Keyboard.print(KEY_ESC); }
size_t Board::writeEsc() { return ::Keyboard.write(KEY_ESC); }

}  // namespace impl

// Instance
impl::Board board;

}  // namespace typing_latency_tester
