// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/print_impl.h"

#include <ArduinoLog.h>

#include <array>
#include <charconv>

namespace typing_latency_tester {
// NOLINTBEGIN(modernize-avoid-c-arrays)

size_t WrapArduinoPrint::print(const char characters[]) {
  return arduino_print_.print(characters);
}

size_t WrapArduinoPrint::print(int32_t val, int base) {
  return arduino_print_.print(val, base);
}

size_t WrapArduinoPrint::print(unsigned int val, int base) {
  return arduino_print_.print(val, base);
}

size_t WrapArduinoPrint::print(unsigned long val, int base) {
  return arduino_print_.print(val, base);
}

size_t WrapArduinoPrint::print(float val) {
  std::array<char, 25> buf{0};
  auto result = std::to_chars(buf.data(), buf.data() + buf.size() - 1, val,
                              std::chars_format::fixed);
  // If conversion failed, log and print an error message
  if (result.ec != std::errc()) {
    Log.warningln("Float conversion error for value: %f", val);
    return arduino_print_.print(R"("float formatting error")");
  }
  return arduino_print_.print(buf.data());
}

size_t WrapArduinoPrint::println() { return arduino_print_.println(); }
size_t WrapArduinoPrint::println(const char characters[]) {
  return arduino_print_.println(characters);
}

int WrapArduinoPrint::availableForWrite() const {
  return arduino_print_.availableForWrite();
}

void WrapArduinoPrint::flush() { arduino_print_.flush(); }

// NOLINTEND(modernize-avoid-c-arrays)
}  // namespace typing_latency_tester
