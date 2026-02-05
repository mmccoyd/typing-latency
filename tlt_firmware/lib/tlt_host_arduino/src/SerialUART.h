/// Empty SerialUART provided as Serial1 for the native platform.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_HOST_ARDUINO_SRC_SERIALUART_H_
#define TLT_FIRMWARE_LIB_TLT_HOST_ARDUINO_SRC_SERIALUART_H_

#include "Print.h"

/// Do nothing UART serial port, to build on native platform for testing.
///
/// Use
///
/// - It init ArduinoLog, passed as a Print*.
/// - Ad hoc debug prints in the code, accessed as the global Serial1
///   after importing SerialUART.h.
class SerialUART : public Print {
  // NOLINTBEGIN(modernize-avoid-c-arrays)
 public:
  void begin(unsigned long baud = 115200) { (void)baud; }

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

extern SerialUART Serial1;

#endif  // TLT_FIRMWARE_LIB_TLT_HOST_ARDUINO_SRC_SERIALUART_H_
