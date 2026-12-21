// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/print_impl.h"

#include <ArduinoLog.h>

#include <array>
#include <charconv>

namespace typing_latency_tester {

size_t WrapArduinoPrint::print(std::string_view text) {
  // A view carries its length and no terminator, so write it by size.
  return arduino_print_.write(text.data(), text.size());
}

size_t WrapArduinoPrint::print(int32_t val, int base) {
  return arduino_print_.print(val, base);
}

size_t WrapArduinoPrint::print(unsigned int val, int base) {
  return arduino_print_.print(val, base);
}

// NOLINTNEXTLINE(runtime/int): matches Arduino's Print.
size_t WrapArduinoPrint::print(unsigned long val, int base) {
  return arduino_print_.print(val, base);
}

size_t WrapArduinoPrint::print(float val) {
  std::array<char, 24> buf;
  auto result = std::to_chars(buf.data(), buf.data() + buf.size(), val,
                              std::chars_format::fixed);
  // If conversion failed, log and print an error message
  if (result.ec != std::errc()) {
    Log.warningln("Float conversion error for value: %f", val);
    return arduino_print_.print(R"("float formatting error")");
  }
  // The text ends where `to_chars` stopped, so no terminator marks it.
  return print(std::string_view{buf.data(), result.ptr});
}

size_t WrapArduinoPrint::println() { return arduino_print_.println(); }
size_t WrapArduinoPrint::println(std::string_view text) {
  const size_t written = print(text);
  return written + arduino_print_.println();
}

int WrapArduinoPrint::availableForWrite() const {
  return arduino_print_.availableForWrite();
}

void WrapArduinoPrint::flush() { arduino_print_.flush(); }

}  // namespace typing_latency_tester
