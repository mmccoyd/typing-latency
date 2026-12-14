// Sequences of keys we type and how much they move the cursor.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_SEQ_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_SEQ_H_

#include <expected>
#include <vector>

#include "pattern/key.h"

namespace typing_latency_tester {

/// Sequence of keys.
//
// Using a std::vector for ease of creation. Likely const static anyway.
using KeySeq = std::vector<Key>;

namespace key {

/// Returns the cursor position change for a sequence of keys.
///
/// Fails if any key isn't modeled.
/// For testing code, to verify a pattern is internally consistent.
[[nodiscard]] std::expected<int, NotModeled> GetDelta(const KeySeq& keys);

}  // namespace key
}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_SEQ_H_
