// `Ok`, from a `tl::expected` to a `std::optional` of its value.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_OK_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_OK_H_

#include <tl/expected.h>

#include <optional>

namespace typing_latency_tester {

/// Returns the value of `result`, or empty, dropping the error.
///
/// For a caller that treats a failure as it treats no value,
/// so one `std::optional` covers both.
/// Rust's `Result::ok`.
template <typename T, typename E>
[[nodiscard]] constexpr std::optional<T> Ok(const tl::expected<T, E>& result) {
  return result ? std::optional<T>{*result} : std::nullopt;
}

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_OK_H_
