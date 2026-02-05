// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board.h"

#include <Adafruit_TinyUSB.h>
#include <Arduino.h>     // The Arduino, that we wrap
#include <ArduinoLog.h>  // Nicer logging to Serial
#include <SerialUART.h>

#include <cstdio>

#include "keyboard.h"
#include "pal/rgb_led.h"

namespace typing_latency_tester {
namespace impl {

namespace {
/// Hardware debug UART baudrate: 921600 works well, or even twice that.
constexpr auto kDebugUartBaudrate = 921600u;

/// Start USB serial, send start message, and return ms time got it or -1
int StartUsbSerial() {
  const auto looking_for_serial_ms = ::millis();
  while (true) {
    if (SerialTinyUSB) {
      // Serial up
      rgb_led::Color(0x00002000u);  // Green
      // Report that as JSON compatible
      ::delay(10);  // A little more time for the listener
      // Send a one-line message that the board is up
      // Use timestamp after delay as a time sync message.
      auto got_serial_ms = ::millis();
      Serial.printf(R"({ )"
                    R"("type": "board boot", )"
                    R"("board": "Typing latency tester", )"
                    R"("USB serial up ms": %6lu )"
                    "}\r\n",
                    got_serial_ms);
      return got_serial_ms;
    }
    if (::millis() - looking_for_serial_ms > 3000) {
      // Give up on serial.
      rgb_led::Color(0x00000020u);  // Blue
      return -1;
    }
  }
}
/// ArduinoLog xxxln() suffix function: Prepend CR \r before ending LF \n
void endLoglnWithCrLf(Print* _logOutput, int) { _logOutput->print("\r"); }
}  // namespace

// Setup
bool Board::Setup() {
  const auto setup_start_ms = ::millis();

  // Debug: Hardware serial UART0
  Serial1.begin(kDebugUartBaudrate);
  // Init ArduinoLog on Serial1, with custom suffix of CR
  // So Log.xxxln() end with CR LF,
  // but Log.xxx() prep the next line to overwrite what they wrote.
  Log.begin(LOG_LEVEL_NOTICE, &Serial1);
  Log.setSuffix(endLoglnWithCrLf);
  Log.noticeln("");
  Log.noticeln("Begin: Typing Latency Tester UART0 debug.");
  Log.noticeln("Setup started at %u ms.", setup_start_ms);

  // LED
  rgb_led::Setup(0x00101000u);  // Yellow

  // Keyboard HID: Setup
  keyboard.Setup();

  // USB serial: To send application data to host in JSON
  // Wait for it to come up, and send boot message, or time out
  const auto got_serial_ms = StartUsbSerial();

  randomSeed(::analogRead(0));

  // Debug: Log if and when got the USB serial
  Log.noticeln("USB serial at %d ms.", got_serial_ms);

  return true;
}

// LED

void Board::Color(uint32_t color) { rgb_led::Color(color); }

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

}  // namespace impl

// Instance
impl::Board board;

}  // namespace typing_latency_tester
