/// No nothing USB CDC to build on host platform for testing.
///
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_ADAFRUIT_USBD_CDC_H_
#define TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_ADAFRUIT_USBD_CDC_H_

#include "Print.h"

/// Do nothing USB CDC, to build on native platform for testing.
///
/// Use
///
/// - Global SerialTinyUSB as the USB serial port,
//    after importing Adafruit_USBD_CDC.h.
class Adafruit_USBD_CDC : public Print {
 public:
  operator bool() const { return true; }

  // Print overrides

  size_t write(uint8_t byte) override {
    (void)byte;
    return 1;
  }

  size_t print(int value, int base = DEC) override {
    (void)value;
    (void)base;
    return 1;
  }
  // NOLINTNEXTLINE(modernize-avoid-c-arrays)
  size_t print(const char characters[]) override {
    (void)characters;
    return 1;
  }

  size_t println() override { return 1; }
  // NOLINTNEXTLINE(modernize-avoid-c-arrays)
  size_t println(const char characters[]) override {
    (void)characters;
    return 1;
  }

  // NOLINTNEXTLINE(build/include_what_you_use): a member, not std::printf.
  size_t printf(const char* format, ...) override {
    (void)format;
    return 1;
  }

  void flush() override {}
};

extern Adafruit_USBD_CDC SerialTinyUSB;

#endif  // TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_ADAFRUIT_USBD_CDC_H_
