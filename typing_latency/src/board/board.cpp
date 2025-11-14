// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "board.h"

#include <Adafruit_TinyUSB.h>
#include <Arduino.h>     // The Arduino, that we wrap
#include <ArduinoLog.h>  // Nicer logging to Serial
#include <class/hid/hid.h>

#include <array>
#include <cstdio>

#include "../../config.h"
#include "rgb_led.h"

namespace typing_latency_tester {
namespace impl {

// HID report descriptor
uint8_t const desc_hid_report[] = {TUD_HID_REPORT_DESC_KEYBOARD()};
// HID object
Adafruit_USBD_HID usb_hid;

// Setup
bool Board::Setup() {
  rgb_led::Setup(0x00101000u);  // Yellow

  // HID: Keyboard setup
  if (kUseUsbBootProtocal) {  // to test on bios or grub
    usb_hid.setBootProtocol(HID_ITF_PROTOCOL_KEYBOARD);
  }
  usb_hid.setPollInterval(1);  // 1 KHz polling interval
  usb_hid.setReportDescriptor(desc_hid_report, sizeof(desc_hid_report));
  usb_hid.setStringDescriptor("Typing latency tester");
  usb_hid.begin();

  // USB: If already enumerated, re-enumerate so HID is added
  if (TinyUSBDevice.mounted()) {
    TinyUSBDevice.detach();
    ::delay(10);
    TinyUSBDevice.attach();
  }

  // Serial: wait for it to come up and show result
  const auto start = ::millis();
  while (true) {
    if (SerialTinyUSB) {
      rgb_led::Color(0x00002000u);  // Green
      // Serial: report up
      auto now = ::millis();
      SerialTinyUSB.println("===========================");
      SerialTinyUSB.printf("Typing latency tester up at%6lu ms", now);
      SerialTinyUSB.println();
      break;
    }
    if (::millis() - start > 3000) {
      rgb_led::Color(0x00000020u);  // Blue
      break;
    }
    ::delay(1);
  }

  randomSeed(::analogRead(0));
  ::Log.begin(LOG_LEVEL_NOTICE, &Serial);

  return true;
}

// LED

void Board::Color(uint32_t color) { rgb_led::Color(color); }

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

namespace {
uint8_t constexpr conv_table[128][2] = {HID_ASCII_TO_KEYCODE};
uint8_t constexpr report_id = 0;

/// Set keycode[0] to key_code for ascii input and send to HID
///
/// '\n' becomes HID_KEY_ENTER
void TypeFromAscii(char ascii) {
  auto idx = uint8_t{ascii};
  uint8_t modifier = 0;
  uint8_t keycode[6] = {0};
  // Find modifier and key_code
  if (conv_table[idx][0]) {
    modifier = KEYBOARD_MODIFIER_LEFTSHIFT;
  }
  keycode[0] = conv_table[idx][1];
  // Press
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardReport(report_id, modifier, keycode);
  // Release
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardRelease(0);
}
}  // namespace

size_t Board::typechar(char character) {
  TypeFromAscii(character);
  return 1;
}

size_t Board::type(int32_t val) {
  std::array<char, 14> buf;
  snprintf(buf.data(), buf.size(), "%ld", val);
  return type(buf.data());
}

size_t Board::type(const char* characters) {
  const char* ptr = characters;
  for (; *ptr != '\0'; ++ptr) {
    TypeFromAscii(*ptr);
  }
  return ptr - characters;
}

size_t Board::TypeKey(const Key& key) {
  uint8_t keycode[6] = {0};
  keycode[0] = key.keycode;
  // Press
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardReport(report_id, key.modifier, keycode);
  // Release
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardRelease(0);
  return 1;
}

// Keyboard timing tests

// size_t Board::pressEsc() { return 0; }
// size_t Board::releaseEsc() { return 0; }
// size_t Board::printEsc() { return 0; }
// size_t Board::writeEsc() { return 0; }

size_t Board::type_metrics_report() {
  uint8_t keycode[6] = {0};
  keycode[0] = HID_KEY_A;
  keycode[1] = HID_KEY_B;
  keycode[2] = HID_KEY_C;
  keycode[3] = HID_KEY_D;

  const auto wait_pre{::micros()};
  while (!usb_hid.ready()) {
    // wait
  }

  uint8_t constexpr report_id = 0;
  uint8_t constexpr modifier = 0;

  // Type
  const auto press_pre{::micros()};
  usb_hid.keyboardReport(report_id, modifier, keycode);
  const auto press_post{::micros()};

  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }

  // Release
  const auto release_pre{::micros()};
  usb_hid.keyboardRelease(0);
  const auto release_post{::micros()};

  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  const auto wait_post{::micros()};
  ::delay(3);

  // Report
  SerialTinyUSB.printf("w:%3lu,    pr:%3lu,  w:%5lu,    re:%3lu,  w:%5lu  us.",
                       press_pre - wait_pre,        // wait till ready to start
                       press_post - press_pre,      // press
                       release_pre - press_post,    // wait till ready
                       release_post - release_pre,  // release
                       wait_post - release_post);   // wait til ready
  SerialTinyUSB.println();
  return 0;
}

}  // namespace impl

// Instance
impl::Board board;

}  // namespace typing_latency_tester
