// Print interface mirroring the Arduino Print class.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_PRINT_H_
#define TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_PRINT_H_

#include <cstddef>
#include <cstdint>

#define DEC 10
#define HEX 16
#define OCT 8
#define BIN 2

/// Base interface matching the Arduino Print class.
///
/// Mirrors Print from ArduinoCore-API/api/Print.h
class Print {
 public:
  virtual ~Print() = default;

  virtual size_t write(uint8_t) = 0;

  // NOLINTNEXTLINE(modernize-avoid-c-arrays)
  virtual size_t print(const char[]) = 0;
  virtual size_t print(int, int = DEC) = 0;

  virtual size_t println() = 0;
  // NOLINTNEXTLINE(modernize-avoid-c-arrays)
  virtual size_t println(const char[]) = 0;

  // NOLINTNEXTLINE(build/include_what_you_use): a member, not std::printf.
  virtual size_t printf(const char* format, ...) = 0;

  virtual void flush() = 0;
};

#endif  // TLT_FIRMWARE_LIB_TLT_NATIVE_ARDUINO_SRC_PRINT_H_
