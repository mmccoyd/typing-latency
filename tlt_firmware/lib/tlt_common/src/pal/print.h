/// Interface to print data, similar to Arduino Print.h.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_PRINT_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_PRINT_H_

#include <cstddef>
#include <cstdint>

#define DEC 10
#define HEX 16
#define OCT 8
#define BIN 2

namespace typing_latency_tester {

/// Interface to print, similar to Arduino Print.h
class TltPrint {
  // NOLINTBEGIN(modernize-avoid-c-arrays)

 public:
  virtual ~TltPrint() = default;

  /// Print characters
  virtual size_t print(const char[]) = 0;
  /// Print integer, in optional base
  virtual size_t print(int32_t, int = DEC) = 0;
  /// Print unsigned integer, in optional base
  virtual size_t print(unsigned int, int = DEC) = 0;
  /// Print unsigned long integer, in optional base
  virtual size_t print(unsigned long, int = DEC) = 0;
  /// Print float, using std::to_chars fixed format
  virtual size_t print(float) = 0;

  /// Print linefeed
  virtual size_t println() = 0;
  /// Print characters with linefeed
  virtual size_t println(const char[]) = 0;

  /// Return number of bytes can write to the out buffer without blocking
  [[nodiscard]] virtual int availableForWrite() const = 0;

  /// Tell the USB stack to send all bytes pending in the buffer
  virtual void flush() = 0;

  // NOLINTEND(modernize-avoid-c-arrays)
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_PRINT_H_
