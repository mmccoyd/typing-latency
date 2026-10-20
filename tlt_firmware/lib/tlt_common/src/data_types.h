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

/// Milliseconds duration specialization of std::chrono::duration as uint64
///
/// 64-bit to ride the RP2350 native 64-bit microsecond counter and so be
/// wrap-free, rather than the 32-bit Arduino milliseconds wrapping at ~49 days.
using Milliseconds = std::chrono::duration<uint64_t, std::milli>;

/// Microseconds duration specialization of std::chrono::duration as uint64
///
/// 64-bit to ride the RP2350 native 64-bit microsecond counter (time_us_64),
/// rather than the 32-bit Arduino microseconds that wrap every ~71.6 minutes.
using Microseconds = std::chrono::duration<uint64_t, std::micro>;

/// Fractional microseconds, as a double count, for spans that aren't a
/// whole number of microseconds, such as the 16,666.67 us of 60 Hz.
///
/// Signed, so it also carries residuals and phase moves. A `Microseconds`
/// converts in implicitly, as that loses nothing; going back takes an
/// explicit `std::chrono::round<Microseconds>` or `floor`.
using MicrosecondsF = std::chrono::duration<double, std::micro>;

}  // namespace impl

/// Suffix of _ms on literals to create Milliseconds: 22_ms
constexpr impl::Milliseconds operator""_ms(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  return impl::Milliseconds(static_cast<uint64_t>(value));
}

/// Suffix of _us on literals to create Microseconds: 12_us
constexpr impl::Microseconds operator""_us(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  return impl::Microseconds(static_cast<uint64_t>(value));
}

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_DATA_TYPES_H_
