// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/board.h"

#include <Adafruit_TinyUSB.h>
#include <Arduino.h>
#include <class/hid/hid.h>

#include <array>

#include "config.h"  // in some cases

namespace typing_latency_tester {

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

//
// === Typing ===
//

namespace {
// HID report descriptor, which might vary in length
// NOLINTNEXTLINE(modernize-avoid-c-arrays,cppcoreguidelines-avoid-c-arrays)
uint8_t const desc_hid_report[] = {TUD_HID_REPORT_DESC_KEYBOARD()};
// HID object
Adafruit_USBD_HID usb_hid;
}  // namespace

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
std::array<std::array<uint8_t, 2>, 128> constexpr conv_table = {
    {HID_ASCII_TO_KEYCODE}};
uint8_t constexpr report_id = 0;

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
  std::array<uint8_t, 6> keycode = {conv_table[idx][1]};
  // Press
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardReport(report_id, modifier, keycode.data());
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

size_t BoardArduino::FormatAndType(int32_t val) {
  std::array<char, 15> buf;  // sign, 10 digits, commas, and null terminator
  snprintf(buf.data(), buf.size(), "%d", val);
  return Type(buf.data());
}

size_t BoardArduino::Type(const char* characters) {
  const char* ptr = characters;
  for (; *ptr != '\0'; ++ptr) {
    TypeFromAscii(*ptr);
  }
  return ptr - characters;
}

size_t BoardArduino::Type(const Key& key) {
  std::array<uint8_t, 6> keycode = {key.keycode};
  // Press
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardReport(report_id, key.modifier, keycode.data());
  // Release
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardRelease(0);
  return 1;
}

}  // namespace typing_latency_tester
