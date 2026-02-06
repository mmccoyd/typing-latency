/// No nothing USB CDC to build on host platform for testing.
///
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_HOST_ARDUINO_SRC_ADAFRUIT_USBD_CDC_H
#define TLT_FIRMWARE_LIB_TLT_HOST_ARDUINO_SRC_ADAFRUIT_USBD_CDC_H

#include "Print.h"

/// Do nothing USB CDC, to build on native platform for testing.
///
/// Use
///
/// - Global SerialTinyUSB as the USB serial port,
//    after importing Adafruit_USBD_CDC.h.
class Adafruit_USBD_CDC : public Print {
  // NOLINTBEGIN(modernize-avoid-c-arrays)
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
  size_t print(const char characters[]) override {
    (void)characters;
    return 1;
  }

  size_t println() override { return 1; }
  size_t println(const char characters[]) override {
    (void)characters;
    return 1;
  }

  size_t printf(const char* format, ...) override {
    (void)format;
    return 1;
  }

  void flush() override {}
  // NOLINTEND(modernize-avoid-c-arrays)
};

extern Adafruit_USBD_CDC SerialTinyUSB;

#endif  // TLT_FIRMWARE_LIB_TLT_HOST_ARDUINO_SRC_ADAFRUIT_USBD_CDC_H
