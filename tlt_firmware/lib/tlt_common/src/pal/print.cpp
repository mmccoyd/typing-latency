// Render a 64-bit unsigned value for the text-printing implementations.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pal/print.h"

#include <array>
#include <charconv>

namespace typing_latency_tester {

size_t TltPrint::printU64(uint64_t value) {
  // Render the digits here so the full value survives the trip through
  // `print(std::string_view)`, the one overload every implementation carries
  // at full width on both the device and the native host.
  std::array<char, 20> buf;  // 20 digits of 2^64 - 1
  auto result = std::to_chars(buf.data(), buf.data() + buf.size(), value);
  // The only failure is a short buffer, which the size above rules out.
  if (result.ec != std::errc()) {
    return print(R"("u64 formatting error")");
  }
  // The digits end where `to_chars` stopped, so no terminator marks it.
  return print(std::string_view{buf.data(), result.ptr});
}

}  // namespace typing_latency_tester
