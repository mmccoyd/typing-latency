// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/board.h"

#include <Adafruit_TinyUSB.h>
#include <Arduino.h>
#include <class/hid/hid.h>

#include <array>

#include "config.h"

///
/// === Typing shared data ===
///

namespace {
/// HID object
Adafruit_USBD_HID usb_hid;

/// HID report descriptor, which might vary in length
// NOLINTNEXTLINE(modernize-avoid-c-arrays,cppcoreguidelines-avoid-c-arrays)
uint8_t constexpr desc_hid_report[] = {TUD_HID_REPORT_DESC_KEYBOARD()};

/// HID report ID, for Tiny USB API.
uint8_t constexpr report_id = 0;

/// Conversion table from ASCII to HID keycode and modifier
std::array<std::array<uint8_t, 2>, 128> constexpr conv_table = {
    {HID_ASCII_TO_KEYCODE}};

/// C buffer for TinyUSB HID to read from
// NOLINTNEXTLINE(modernize-avoid-c-arrays,cppcoreguidelines-avoid-c-arrays)
uint8_t keycode[6] = {0};

/// Flag that host recieved typed key report
/// Used by Type(Key)
volatile bool report_ack = false;
}  // namespace

///
/// === Callback from TinyUSB HID ===
///

extern "C" {
/// Callback sets ack flag. Invoked when sent report is acknowledged by host.
void tud_hid_report_complete_cb(uint8_t, uint8_t const*, uint16_t) {
  report_ack = true;
}
}

namespace typing_latency_tester {

//
// === Typing ===
//

bool BoardArduino::Setup() {
  // Setup USB HID keyboard
  if (kUseUsbBootProtocal) {  // to test on bios or grub
    usb_hid.setBootProtocol(HID_ITF_PROTOCOL_KEYBOARD);
  }
  usb_hid.setPollInterval(1);  // 1 KHz polling interval
  usb_hid.setReportDescriptor(desc_hid_report, sizeof(desc_hid_report));
  usb_hid.setStringDescriptor("Typing latency tester");
  usb_hid.begin();

  // USB re-enumerate: If already enumerated, re-enumerate so HID is added
  if (TinyUSBDevice.mounted()) {
    TinyUSBDevice.detach();
    ::delay(10);
    TinyUSBDevice.attach();
  }

  return true;
}

namespace {

/// Set keycode[0] to key_code for ascii input and send to HID
///
/// '\n' becomes HID_KEY_ENTER
void TypeFromAscii(char ascii) {
  // Convert char to int to use as index
  auto idx = uint8_t{ascii};
  // Find modifier and key_code
  uint8_t modifier = 0;
  if (conv_table[idx][0]) {
    modifier = KEYBOARD_MODIFIER_LEFTSHIFT;
  }
  memset(keycode, 0, sizeof(keycode));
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

size_t BoardArduino::Type(char character) {
  TypeFromAscii(character);
  return 1;
}

size_t BoardArduino::Type(const char* characters) {
  const char* ptr = characters;
  for (; *ptr != '\0'; ++ptr) {
    TypeFromAscii(*ptr);
  }
  return ptr - characters;
}

size_t BoardArduino::FormatAndType(int32_t val) {
  std::array<char, 15> buf;  // sign, 10 digits, commas, and null terminator
  snprintf(buf.data(), buf.size(), "%d", val);
  return Type(buf.data());
}

HidTimes BoardArduino::Type(const Key& key) {
  // Store queue and ack times for press and release
  HidTimes times;
  memset(keycode, 0, sizeof(keycode));
  keycode[0] = key.keycode;

  // Press
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  report_ack = false;
  times.press_us = micros();
  usb_hid.keyboardReport(report_id, key.modifier, keycode);

  // Wait for ack and store time
  while (!report_ack) {
    TinyUSBDevice.task();
  }
  report_ack = false;
  times.press_ack_delay_us = micros() - times.press_us;

  // Release
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  times.release_delay_us = micros() - times.press_us;
  usb_hid.keyboardRelease(0);

  // Wait for ack and store time
  while (!report_ack) {
    TinyUSBDevice.task();
  }
  report_ack = false;
  times.release_ack_delay_us = micros() - times.press_us;

  return times;
}

///
/// === Brightness and Timing ===
///

uint32_t BoardArduino::Read() const { return analogRead(pin_); }

impl::Microseconds BoardArduino::micros() const {
  return impl::Microseconds(::micros());
}
impl::Milliseconds BoardArduino::millis() const {
  return impl::Milliseconds(::millis());
}
void BoardArduino::delayMicroseconds(impl::Microseconds us) {
  ::delayMicroseconds(us.count());
}
void BoardArduino::delay(impl::Milliseconds ms) { ::delay(ms.count()); }

}  // namespace typing_latency_tester
