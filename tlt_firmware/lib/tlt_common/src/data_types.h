/// Data types for brightness and time
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_DATA_TYPES_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_DATA_TYPES_H_

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace typing_latency_tester {

/// Brightness reading from the light sensor.
class Brightness {
 public:
  Brightness() = default;
  constexpr explicit Brightness(int32_t value) : value_(value) {}

  // Value access
  [[nodiscard]] int32_t value() const { return value_; }
  explicit operator int32_t() const { return value_; }

  // Comparison
  bool operator==(const Brightness& other) const {
    return value_ == other.value_;
  }
  bool operator!=(const Brightness& other) const { return !(*this == other); }
  bool operator<(const Brightness& other) const {
    return value_ < other.value_;
  }
  bool operator<=(const Brightness& other) const {
    return !(other.value_ < value_);
  }

  // Math
  Brightness operator+(const Brightness& other) const {
    return Brightness(value_ + other.value_);
  }
  Brightness operator-(const Brightness& other) const {
    return Brightness(value_ - other.value_);
  }
  /// Return float multiple, floored to nearest integer
  Brightness operator*(float multiplier) const {
    return Brightness(static_cast<int32_t>(std::floor(value_ * multiplier)));
  }

 private:
  int32_t value_{};
};

// Math
inline Brightness abs(const Brightness& brightness) {
  return Brightness(std::abs(brightness.value()));
}

namespace impl {

/// Milliseconds duration specialization of std::chrono::duration as int32
///
/// Matching Arduino milliseconds int32 instead of normal C++ int45
using Milliseconds = std::chrono::duration<uint32_t, std::milli>;

/// Microseconds duration specialization of std::chrono::duration as int32
///
/// Matching Arduino microseconds int32 instead of normal C++ int55
using Microseconds = std::chrono::duration<uint32_t, std::micro>;

}  // namespace impl

/// Suffix of _ms on literals to create Milliseconds: 22_ms
constexpr impl::Milliseconds operator""_ms(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  return impl::Milliseconds(static_cast<uint32_t>(value));
}

/// Suffix of _us on literals to create Microseconds: 12_us
constexpr impl::Microseconds operator""_us(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  return impl::Microseconds(static_cast<uint32_t>(value));
}

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_DATA_TYPES_H_
