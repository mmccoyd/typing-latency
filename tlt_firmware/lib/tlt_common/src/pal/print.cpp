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
  std::array<char, 21> buf{0};  // 20 digits of 2^64 - 1, plus terminator
  auto result = std::to_chars(buf.data(), buf.data() + buf.size() - 1, value);
  // The only failure is a short buffer, which the size above rules out.
  if (result.ec != std::errc()) {
    return print(R"("u64 formatting error")");
  }
  return print(buf.data());
}

}  // namespace typing_latency_tester
