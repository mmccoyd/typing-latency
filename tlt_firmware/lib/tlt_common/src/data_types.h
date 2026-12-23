// Data types for brightness and time.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT
//
// Brightness readings
//
// -  `RawBright`: Raw sensor reading
// -  `CleanedBright`: Brightness averaged from reads
//
// Time
//
// -  `Milliseconds`: 64-bit point in time
// -  `Microseconds`: 64-bit point in time
// -  `MicrosecondsF`: Double
// -  `SpanUs`: 32-bit span the code bounds, never a time
// -  `SpanMs`: 32-bit span the code bounds, never a time
// -  `OffsetUs`: 32-bit signed distance from a reference, never a time
// -  `SpanOf`: the one place an offset becomes a span

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_DATA_TYPES_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_DATA_TYPES_H_

#include <chrono>
#include <cmath>
#include <compare>  // IWYU pragma: keep, for <=>
#include <cstdint>
#include <cstdlib>
#include <expected>
#include <utility>

namespace typing_latency_tester {

/// Brightness in whole ADC codes: a sensor read, or a value made from reads.
///
/// A read's 12 bits are stored, but the ADC's effective bits are fewer,
/// 8.7 on the RP2040 and 9.2 on the RP2350, so its low ~3 bits are noise.
/// Averaging recovers bits from there: see `CleanedBright`.
class RawBright {
 public:
  RawBright() = default;
  constexpr explicit RawBright(int32_t value) : value_(value) {}

  // Value access
  [[nodiscard]] constexpr int32_t value() const { return value_; }
  constexpr explicit operator int32_t() const { return value_; }

  // Comparison, by value: `<=>` supplies the four orderings and `==`
  constexpr auto operator<=>(const RawBright& other) const = default;

  // Math
  constexpr RawBright operator+(const RawBright& other) const {
    return RawBright(value_ + other.value_);
  }
  constexpr RawBright operator-(const RawBright& other) const {
    return RawBright(value_ - other.value_);
  }
  /// Returns the product with `multiplier`, rounded down to a whole code.
  RawBright operator*(float multiplier) const {
    return RawBright(static_cast<int32_t>(
        std::floor(static_cast<float>(value_) * multiplier)));
  }

 private:
  int32_t value_{};
};

// Math
[[nodiscard]] inline RawBright abs(const RawBright& brightness) {
  return RawBright(std::abs(brightness.value()));
}

/// Brightness averaged from reads, in units of a fixed fraction of a code.
///
/// In that unit the average keeps its sub-code bits.
///
/// The steps are units, not precision. Averaging brings the ADC's noise
/// down to about 11 effective bits, short of the 12 stored, but rounding
/// to whole codes would add its own error at that scale and coarsen where
/// interpolation places a crossing.
///
/// A sibling of `RawBright` with the same arithmetic, distinct so the two
/// can't be compared or mixed by accident. The unit comes from where the
/// value was made; the subsample reduction in `sample/ms_window.h` sets it.
/// A code value enters through `FromCodes` with that count.
class CleanedBright {
 public:
  CleanedBright() = default;
  constexpr explicit CleanedBright(int32_t value) : value_(value) {}

  /// `codes` in units of `1 / per_code` code, exactly.
  [[nodiscard]] static constexpr CleanedBright FromCodes(RawBright codes,
                                                         int32_t per_code) {
    return CleanedBright(codes.value() * per_code);
  }

  // Value access
  [[nodiscard]] constexpr int32_t value() const { return value_; }

  // Comparison, by value: `<=>` supplies the four orderings and `==`
  constexpr auto operator<=>(const CleanedBright& other) const = default;

  // Math
  constexpr CleanedBright operator+(const CleanedBright& other) const {
    return CleanedBright(value_ + other.value_);
  }
  constexpr CleanedBright operator-(const CleanedBright& other) const {
    return CleanedBright(value_ - other.value_);
  }

 private:
  int32_t value_{};
};

namespace impl {

/// A millisecond point in time, as uint64 std::chrono::duration.
///
/// 64-bit to be wrap-free and to match the RP2040/2350 native microsecond
/// counter;
/// Arduino's 32-bit millisecond wraps at ~49 days.
using Milliseconds = std::chrono::duration<uint64_t, std::milli>;

/// A microsecond point in time, as uint64 std::chrono::duration.
///
/// 64-bit to be wrap-free and to match the RP2040/2350 native microsecond
/// counter (time_us_64);
/// Arduino's 32-bit microsecond wraps at ~71.6 minutes.
using Microseconds = std::chrono::duration<uint64_t, std::micro>;

/// Span in microseconds as uint32: a distance the code bounds.
///
/// Never a clock reading.
///
/// 32-bit microseconds wrap at ~71.6 minutes, so a span is only ever
/// measured from a nearby reference, such as a sample, ack, or goal
/// crossing from its key press.
///
/// Chrono narrows a `Microseconds` into a span implicitly and silently,
/// so the code that makes it must ensure the value fits.
using SpanUs = std::chrono::duration<uint32_t, std::micro>;

/// Span in milliseconds as uint32: a latency, or another bounded distance.
///
/// Never a clock reading. See `SpanUs`.
using SpanMs = std::chrono::duration<uint32_t, std::milli>;

/// Offset in microseconds as int32: a time from a nearby reference.
///
/// The time can precede the reference,
/// such as a subsample center from its key press.
///
/// Never a clock reading.
///
/// Signed, so it covers ~35.8 minutes either side
/// of the reference.
/// Like a span, the code that makes it must ensure the value fits.
///
/// Don't mix it with a span in arithmetic. Chrono's common type of the two
/// is the unsigned one, so a negative offset would wrap to a huge span, and
/// inside chrono's templates `-Wconversion` can't see it. Convert first: a
/// span constant becomes an offset by casting its count, as
/// `sample/ms_window.h` does, and an offset becomes a span by `SpanOf`.
using OffsetUs = std::chrono::duration<int32_t, std::micro>;

/// The offset is negative: it precedes its reference, so it has no span.
struct NegativeOffset {};

/// Converts an offset to a span, when it doesn't precede its reference.
///
/// The only conversion from an offset to a span,
/// so the sign check lives here.
[[nodiscard]] constexpr std::expected<SpanUs, NegativeOffset> SpanOf(
    OffsetUs offset) {
  if (offset < OffsetUs::zero()) {
    return std::unexpected(NegativeOffset{});
  }
  return SpanUs{static_cast<uint32_t>(offset.count())};
}

/// Fractional microseconds, as a double count.
///
/// For spans that aren't a whole number of microseconds,
/// such as the 16,666.67 μs of 60 Hz.
///
/// Signed, so it also carries residuals and phase moves. A `Microseconds`
/// converts in implicitly, as that loses nothing; going back takes an
/// explicit `std::chrono::round<Microseconds>` or `floor`.
using MicrosecondsF = std::chrono::duration<double, std::micro>;

/// Stops the build at a literal too large for its span.
///
/// Declared and never defined: it isn't `constexpr`, so a suffix that
/// reaches it fails its compile-time evaluation, and the error names it.
void LiteralExceedsSpan();

}  // namespace impl

// A literal is a span, never a clock reading, so the suffixes make the
// 32-bit types. Adding one to a `Microseconds` widens it back.
// Each suffix is `consteval` and checks the range, so a literal that
// would wrap its span, about 71 minutes of μs, doesn't compile.

/// Suffix of _ms on literals to create a SpanMs: 22_ms.
consteval impl::SpanMs operator""_ms(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  if (!std::in_range<impl::SpanMs::rep>(value)) {
    impl::LiteralExceedsSpan();
  }
  return impl::SpanMs(static_cast<impl::SpanMs::rep>(value));
}

/// Suffix of _us on literals to create a SpanUs: 12_us.
consteval impl::SpanUs operator""_us(
    unsigned long long value) {  // NOLINT(runtime/int), has to be long long
  if (!std::in_range<impl::SpanUs::rep>(value)) {
    impl::LiteralExceedsSpan();
  }
  return impl::SpanUs(static_cast<impl::SpanUs::rep>(value));
}

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_DATA_TYPES_H_
