// Sequences of keys we type and how much they move the cursor.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_SEQ_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_SEQ_H_

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <initializer_list>
#include <utility>

#include "pattern/key.h"

namespace typing_latency_tester {

namespace impl {

/// Stops the build at a key sequence longer than `KeySeq::kCapacity`.
///
/// Declared and never defined: it isn't `constexpr`, so a sequence that
/// reaches it fails its compile-time evaluation, and the error names it.
void KeySeqExceedsCapacity();

}  // namespace impl

/// Sequence of keys, typed in order.
///
/// Holds at most `kCapacity` keys and is built only at compile time,
/// so a longer sequence fails the build.
class KeySeq {
 public:
  /// Most keys a sequence can hold.
  static constexpr size_t kCapacity = 16;

  /// Constructs an empty sequence.
  constexpr KeySeq() = default;

  /// Constructs from keys in typing order.
  consteval KeySeq(std::initializer_list<Key> keys) {
    // Refuse what the array can't hold, before writing past it.
    if (keys.size() > kCapacity) {
      impl::KeySeqExceedsCapacity();
    }
    for (const Key& key : keys) {
      keys_[size_++] = key;
    }
  }

  /// The number of keys.
  [[nodiscard]] constexpr size_t size() const { return size_; }
  /// Returns the first key, for a range-`for`.
  [[nodiscard]] constexpr const Key* begin() const { return keys_.data(); }
  /// Returns one past the last key, for a range-`for`.
  [[nodiscard]] constexpr const Key* end() const { return begin() + size_; }

 private:
  std::array<Key, kCapacity> keys_{};
  uint8_t size_ = 0;
  static_assert(std::in_range<uint8_t>(kCapacity));
};

namespace key {

/// Returns the cursor position change for a sequence of keys.
///
/// Fails if any key isn't modeled.
/// For testing code, to verify a pattern is internally consistent.
[[nodiscard]] std::expected<int, NotModeled> GetDelta(const KeySeq& keys);

}  // namespace key
}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PATTERN_KEY_SEQ_H_
