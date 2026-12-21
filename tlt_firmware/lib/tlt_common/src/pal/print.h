// Interface to print data, similar to Arduino Print.h.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_PRINT_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_PRINT_H_

#include <cstddef>
#include <cstdint>
#include <string_view>

#define DEC 10
#define HEX 16
#define OCT 8
#define BIN 2

namespace typing_latency_tester {

/// Interface to print, similar to Arduino Print.h.
class TltPrint {
 public:
  virtual ~TltPrint() = default;

  /// Prints text, all of the view, which needs no terminator.
  virtual size_t print(std::string_view) = 0;
  /// Prints integer, in optional base.
  virtual size_t print(int32_t, int = DEC) = 0;
  /// Prints unsigned integer, in optional base.
  virtual size_t print(unsigned int, int = DEC) = 0;
  /// Prints unsigned long integer, in optional base.
  // NOLINTNEXTLINE(runtime/int): matches Arduino's Print.
  virtual size_t print(unsigned long, int = DEC) = 0;
  /// Prints float, using std::to_chars fixed format.
  virtual size_t print(float) = 0;

  /// Prints unsigned 64-bit integer, in decimal.
  ///
  /// Concrete, and composed over the text overload above, since the
  /// Arduino Print behind each implementation tops out at `unsigned long`,
  /// 32 bits on the RP2040 and RP2350 targets.
  /// The name stays distinct from `print` because `uint64_t` is
  /// `unsigned long` on the native test host, where a one-argument
  /// `print` call would be ambiguous against the defaulted-base overload.
  /// One name keeps device and native on the same path.
  size_t printU64(uint64_t);

  /// Prints linefeed.
  virtual size_t println() = 0;
  /// Prints text with linefeed.
  virtual size_t println(std::string_view) = 0;

  /// Returns number of bytes can write to the out buffer without blocking.
  [[nodiscard]] virtual int availableForWrite() const = 0;

  /// Tells the USB stack to send all bytes pending in the buffer.
  virtual void flush() = 0;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_PRINT_H_
