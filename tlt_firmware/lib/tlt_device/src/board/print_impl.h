// Wrapper uses an Arduino Print to print data to host.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_BOARD_PRINT_IMPL_H_
#define TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_BOARD_PRINT_IMPL_H_

#include <Print.h>

#include <cstddef>

#include "pal/print.h"

namespace typing_latency_tester {

/// Wrapper using Adafruit_USBD_CDC to print data to host.
class WrapArduinoPrint : public TltPrint {
 public:
  constexpr explicit WrapArduinoPrint(Print& arduino_print)
      : arduino_print_(arduino_print) {}
  ~WrapArduinoPrint() override = default;

  // NOLINTBEGIN(modernize-avoid-c-arrays)

  size_t print(const char[]) override;
  size_t print(int32_t, int = DEC) override;
  size_t print(unsigned int, int = DEC) override;
  size_t print(unsigned long, int = DEC) override;
  size_t print(float) override;

  size_t println() override;
  size_t println(const char[]) override;

  [[nodiscard]] int availableForWrite() const override;

  void flush() override;

  // NOLINTEND(modernize-avoid-c-arrays)

 private:
  Print& arduino_print_;
};

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_BOARD_PRINT_IMPL_H_
