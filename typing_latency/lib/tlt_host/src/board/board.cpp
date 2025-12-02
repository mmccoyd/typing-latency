// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "board.h"

// #include <Adafruit_TinyUSB.h>
// #include <Arduino.h>     // The Arduino, that we wrap
// #include <ArduinoLog.h>  // Nicer logging to Serial
// #include <class/hid/hid.h>

#include <array>
#include <cstdio>

#include "board/rgb_led.h"
#include "config.h"

namespace typing_latency_tester {
namespace impl {

// HID report descriptor
// uint8_t const desc_hid_report[] = {TUD_HID_REPORT_DESC_KEYBOARD()};
// HID object
// Adafruit_USBD_HID usb_hid;

// Setup
bool Board::Setup() { return true; }

// LED

void Board::Color(uint32_t color) {}

// Pins

int Board::analogRead() { return 5; }

// Timing

Microseconds Board::micros() { return Microseconds(0); }
Milliseconds Board::millis() { return Milliseconds(0); }
void Board::delayMicroseconds(Microseconds us) {}
void Board::delay(Milliseconds ms) {}

// Serial

size_t Board::print(int32_t val) { return 1; }
size_t Board::print(const char* characters) { return 1; }

size_t Board::println() { return 1; }
size_t Board::println(int32_t val) { return 1; }
size_t Board::println(const char* characters) { return 1; }

size_t Board::write(char character) { return 1; }

// Keyboard

namespace {
// uint8_t constexpr conv_table[128][2] = {HID_ASCII_TO_KEYCODE};
// uint8_t constexpr report_id = 0;

/// Set keycode[0] to key_code for ascii input and send to HID
///
/// '\n' becomes HID_KEY_ENTER
void TypeFromAscii(char ascii) {}
}  // namespace

size_t Board::typechar(char character) { return 1; }

size_t Board::type(int32_t val) { return 1; }

size_t Board::type(const char* characters) { return 1; }

size_t Board::TypeKey(const Key& key) { return 1; }

// Keyboard timing tests

size_t Board::type_metrics_report() { return 0; }

}  // namespace impl

// Instance
impl::Board board;

}  // namespace typing_latency_tester
