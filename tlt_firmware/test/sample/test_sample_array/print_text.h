// TltPrint that keeps what's printed as text, for reading JSON fields back
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_TEST_SAMPLE_TEST_SAMPLE_ARRAY_PRINT_TEXT_H_
#define TLT_FIRMWARE_TEST_SAMPLE_TEST_SAMPLE_ARRAY_PRINT_TEXT_H_

#include <cstddef>
#include <cstdint>
#include <sstream>
#include <string>

#include "pal/print.h"

namespace typing_latency_tester {

/// Keeps everything printed as text, so a test can read the JSON fields
class PrintText : public TltPrint {
  // NOLINTBEGIN(modernize-avoid-c-arrays)

 public:
  size_t print(const char characters[]) override { return Add(characters); }
  size_t print(int32_t v, int = DEC) override { return Add(v); }
  size_t print(unsigned int v, int = DEC) override { return Add(v); }
  size_t print(unsigned long v, int = DEC) override { return Add(v); }
  size_t print(float v) override { return Add(v); }
  size_t println() override { return Add("\n"); }
  size_t println(const char characters[]) override {
    Add(characters);
    return Add("\n");
  }
  [[nodiscard]] int availableForWrite() const override { return 0; }
  void flush() override {}

  [[nodiscard]] std::string Text() const { return out_.str(); }

  // NOLINTEND(modernize-avoid-c-arrays)

 private:
  template <typename T>
  size_t Add(const T& v) {
    out_ << v;
    return 1;
  }
  std::ostringstream out_;
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_TEST_SAMPLE_TEST_SAMPLE_ARRAY_PRINT_TEXT_H_
