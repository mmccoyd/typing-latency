// Test TltPrint::printU64, the full-width path for device timestamps
//
// printU64 renders the digits itself because the Arduino Print behind each
// implementation tops out at `unsigned long`, 32 bits on the RP2040 and
// RP2350 targets. These cases pin the values a narrowing path gets wrong.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <gtest/gtest.h>

#include <cstdint>
#include <string>
#include <string_view>

#include "pal/print.h"

using typing_latency_tester::TltPrint;

namespace {

/// Captures the characters printU64 hands to the text overload.
class PrintCapture : public TltPrint {
 public:
  size_t print(std::string_view text) override {
    out_ += text;
    return out_.size();
  }

  /// The rest of the interface, which printU64 composes over the text one.
  size_t print(int32_t /*value*/, int /*base*/ = DEC) override { return 0; }
  size_t print(unsigned int /*value*/, int /*base*/ = DEC) override {
    return 0;
  }
  // NOLINTNEXTLINE(runtime/int): matches Arduino's Print.
  size_t print(unsigned long /*value*/, int /*base*/ = DEC) override {
    return 0;
  }
  size_t print(float /*value*/) override { return 0; }
  size_t println() override { return 0; }
  size_t println(std::string_view /*text*/) override { return 0; }
  [[nodiscard]] int availableForWrite() const override { return 0; }
  void flush() override {}

  [[nodiscard]] const std::string& out() const { return out_; }

 private:
  std::string out_;
};

}  // namespace

/// Test: A value past the 32-bit range keeps its high half.
TEST(PrintU64, AboveThirtyTwoBits) {
  PrintCapture capture;
  // One 32-bit range plus a remainder, so a narrowing path prints only 12345
  capture.printU64(0x1'0000'0000ULL + 12'345);
  EXPECT_EQ(capture.out(), "4294979641");
}

/// Test: The largest 64-bit value fits the buffer and renders whole.
TEST(PrintU64, MaxValue) {
  PrintCapture capture;
  capture.printU64(UINT64_MAX);
  EXPECT_EQ(capture.out(), "18446744073709551615");
}

/// Test: Zero renders as a single digit.
TEST(PrintU64, Zero) {
  PrintCapture capture;
  capture.printU64(0);
  EXPECT_EQ(capture.out(), "0");
}
