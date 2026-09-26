// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/board.h"

#include <Adafruit_TinyUSB.h>
#include <Arduino.h>
#include <ArduinoLog.h>
#include <class/hid/hid.h>
#include <pico/time.h>  // time_us_64, sleep_us: 64-bit-native clock and delay

#include <array>
#include <charconv>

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

/// Callback flag that TinyUSB finished the host-acknowledged report transfer.
/// Used by Type(Key)
volatile bool tinyusb_report_ack{false};

/// Callback time of the report ack, if tinyusb_report_ack is set.
/// Used by Type(Key)
volatile unsigned long report_ack_time_us{0};

}  // namespace

///
/// === Callback from TinyUSB HID ===
///

extern "C" {
/// Callback sets ack flag. Invoked when sent report is acknowledged by host.
void tud_hid_report_complete_cb(uint8_t, uint8_t const*, uint16_t) {
  report_ack_time_us = micros();
  tinyusb_report_ack = true;
}
}

namespace typing_latency_tester {

//
// === Typing ===
//

bool BoardArduino::Setup() {
  // Setup USB HID keyboard
  //
  // Advertise boot protocol support, HID subclass 1, protocol 1.
  // It's a fixed protocol that BIOS, bootloaders, and Embassy's stock
  // host keyboard class (KbdHandler) look for;
  // the project's fake computer uses Embassy.
  // The tester's report protocol is already identical to the boot protocol
  // on the wire.
  // TinyUSB starts and stays in the report protocol unless the host asks it
  // to switch to the boot protocol, with SET_PROTOCOL.
  usb_hid.setBootProtocol(HID_ITF_PROTOCOL_KEYBOARD);
  // 1 KHz polling interval
  usb_hid.setPollInterval(1);
  // Set tester's report protocol description to match the above boot protocol.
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

/// Log a prior HID ack which we never cleared
void log_missed_ack() {
  Log.warningln("The ack flag from a prior HID typing report is still set.");
  Log.warningln(
      "  The buffer keycodes in the prior report were: %d %d %d %d %d %d",
      keycode[0], keycode[1], keycode[2], keycode[3], keycode[4], keycode[5]);
}

/// Press and release key for char, waiting for ack of each.
///
/// Maps ASCII to its keycode and sends it, unless the mapping is a blocked
/// key (enter or tab, for example from '\n' or '\t'), which is dropped.
void TypeFromAscii(char ascii) {
  // Map ASCII to keycode up front, so we can screen it before any USB work.
  const uint8_t code = conv_table[uint8_t{ascii}][1];

  // Safety guard: the tester never presses enter or tab.
  // If the char maps to one (for example '\n' -> enter, '\t' -> tab),
  // drop it and log. Bail before the handshake below, which would otherwise
  // wait forever on an ack for a report we never send.
  if (key::IsBlocked(code)) {
    Log.errorln("BLOCKED type of 0x%02X: keycode %d is enter or tab.",
                uint8_t{ascii}, code);
    return;
  }

  // Log if we missed clearing a prior typing ack, and clear flag
  if (tinyusb_report_ack) {
    log_missed_ack();
    Log.warningln("Clearing flag and proceeding with trying '%c'.", ascii);
    tinyusb_report_ack = false;
  }

  // Set keycode and modifier
  memset(keycode, 0, sizeof(keycode));
  keycode[0] = code;
  const uint8_t modifier =
      (conv_table[uint8_t{ascii}][0] ? KEYBOARD_MODIFIER_LEFTSHIFT : 0);

  // Press
  // Should be redundant with tinyusb_report_ack, once started.
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardReport(report_id, modifier, keycode);

  // Wait for ack, then clear flag
  while (!tinyusb_report_ack) {
    TinyUSBDevice.task();
  }
  tinyusb_report_ack = false;

  // Release
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  usb_hid.keyboardRelease(0);

  // Wait for ack, then clear flag
  while (!tinyusb_report_ack) {
    TinyUSBDevice.task();
  }
  tinyusb_report_ack = false;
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
  std::array<char, 15> buf;  // sign, 10 digits, 3 commas, and null terminator
  snprintf(buf.data(), buf.size(), "%d", static_cast<int>(val));
  return Type(buf.data());
}

size_t BoardArduino::FormatFloatAndType(float val) {
  std::array<char, 25> buf{0};
  auto result = std::to_chars(buf.data(), buf.data() + buf.size() - 1, val,
                              std::chars_format::fixed);
  // If conversion failed, log and type an error message
  if (result.ec != std::errc()) {
    Log.warningln("Float conversion error for value: %f", val);
    return Type(R"("float formatting error")");
  }
  return Type(buf.data());
}

HidTimes BoardArduino::Type(const Key& key) {
  // Store queue and ack times for press and release
  HidTimes times;

  // Safety guard: the tester never presses enter or tab.
  // Skip a blocked key and return empty times.
  // Bail before the handshake, which would hang on an ack we never trigger.
  if (key::IsBlocked(key.keycode)) {
    Log.errorln("BLOCKED key: keycode %d is enter or tab.", key.keycode);
    return times;
  }

  // Log if we missed clearing a prior typing ack, and clear flag
  if (tinyusb_report_ack) {
    log_missed_ack();
    Log.warningln("Clearing flag and proceeding with trying key %d.",
                  key.keycode);
    tinyusb_report_ack = false;
  }

  // Set keycode
  memset(keycode, 0, sizeof(keycode));
  keycode[0] = key.keycode;

  // HID should be ready because we passed tinyusb_report_ack check.
  // But wait if it is not.
  bool press_pre_waited = false;
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
    if (!press_pre_waited) {
      Log.warningln("USB HID not ready to send key %d. Waiting...",
                    key.keycode);
      press_pre_waited = true;
    }
  }

  // Press
  times.press_us = micros();
  usb_hid.keyboardReport(report_id, key.modifier, keycode);

  // Wait for ack and store time
  while (!tinyusb_report_ack) {
    TinyUSBDevice.task();
  }
  // report_ack_time_us is 32-bit (atomic volatile, written in the HID ISR),
  // so take the delta modulo 2^32 against the low half of press_us. The ack
  // lands microseconds after the press, so the modular delta is always correct.
  times.press_ack_delay_us =
      impl::Microseconds(static_cast<uint32_t>(report_ack_time_us) -
                         static_cast<uint32_t>(times.press_us.count()));
  tinyusb_report_ack = false;

  // Release
  while (!usb_hid.ready()) {
    TinyUSBDevice.task();
  }
  times.release_delay_us = micros() - times.press_us;
  usb_hid.keyboardRelease(0);

  // Wait for ack and store time
  while (!tinyusb_report_ack) {
    TinyUSBDevice.task();
  }
  // Same 32-bit modular delta as the press ack (see note above).
  times.release_ack_delay_us =
      impl::Microseconds(static_cast<uint32_t>(report_ack_time_us) -
                         static_cast<uint32_t>(times.press_us.count()));
  tinyusb_report_ack = false;

  return times;
}

size_t BoardArduino::Type(const KeySeq& keys) {
  // Type each key
  for (auto k : keys) {
    Type(k);
  }
  return keys.size();
}

///
/// === Brightness and Timing ===
///

Brightness BoardArduino::Read() const { return Brightness{analogRead(pin_)}; }

impl::Microseconds BoardArduino::micros() const {
  // 64-bit hardware counter (low 32 bits are Arduino's wrapping ::micros()).
  return impl::Microseconds(time_us_64());
}
impl::Milliseconds BoardArduino::millis() const {
  // Recompute from the 64-bit base so ms is wrap-free too, rather than the
  // 32-bit Arduino ::millis() that wraps at ~49 days.
  return impl::Milliseconds(time_us_64() / 1'000);
}
void BoardArduino::delayMicroseconds(impl::Microseconds us) {
  // sleep_us takes uint64_t natively, so no narrowing of the 64-bit count.
  sleep_us(us.count());
}
void BoardArduino::delay(impl::Milliseconds ms) { ::delay(ms.count()); }

void BoardArduino::DelayRandomMicros(impl::Microseconds max) {
  // A hardware ring-oscillator RNG gives a fresh value each run. jitter is a
  // small sub-interval decorrelation delay and hwrand32() is 32-bit, so keep
  // the span and jitter 32-bit.
  const uint32_t span = static_cast<uint32_t>(max.count());
  const uint32_t jitter = (span == 0) ? 0 : rp2040.hwrand32() % span;
  sleep_us(jitter);
}

}  // namespace typing_latency_tester
