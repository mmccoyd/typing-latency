// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "board.h"

#include <Arduino.h>     // The Arduino, that we wrap
#include <ArduinoLog.h>  // Nicer logging to Serial
// #include <Keyboard.h>
#include <Adafruit_TinyUSB.h>

#include "rgb_led.h"

namespace typing_latency_tester {
namespace impl {

// Setup
bool Board::Setup() {
  rgb_led::Setup(0x00200000u);  // Red

  // Serial: wait for it to come up and show result
  const auto start = ::millis();
  while (true) {
    if (SerialTinyUSB) {
      rgb_led::Color(0x00002000u);  // Green
      // Serial: report up
      SerialTinyUSB.printf("TinyUSB up at%6lu ms", millis());
      SerialTinyUSB.println();
      break;
    }
    if (::millis() - start > 3000) {
      rgb_led::Color(0x00000020u);  // Blue
      break;
    }
    ::delay(1);
  }

  // ::Keyboard.begin();    // Keyboard device for typing latency. Over USB

  randomSeed(::analogRead(0));
  ::Log.begin(LOG_LEVEL_NOTICE, &Serial);

  return true;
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

size_t Board::type(int32_t val) { return 0; }
size_t Board::type(const char* characters) { return 0; }

size_t Board::typeln() { return 0; }
size_t Board::typeln(int32_t val) { return 0; }
size_t Board::typeln(const char* characters) { return 0; }

size_t Board::typechar(char character) { return 0; }

// Keyboard timing tests

size_t Board::pressEsc() { return 0; }
size_t Board::releaseEsc() { return 0; }
size_t Board::printEsc() { return 0; }
size_t Board::writeEsc() { return 0; }

// LED

void Board::Color(uint32_t color) { rgb_led::Color(color); }

}  // namespace impl

// Instance
impl::Board board;

}  // namespace typing_latency_tester
