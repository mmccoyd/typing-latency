// User-selected monitor refresh Hz.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_USER_HZ_SELECTION_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_USER_HZ_SELECTION_H_

#include "config.h"
#include "data_types.h"

namespace typing_latency_tester {

/// User-selected monitor refresh Hz.
///
/// Selection is from among those in `kMonitorHzOptions` in `config.h`,
/// which has at least one element, and whose elements are positive numeric.
class UserHzSelection {
 public:
  /// Selects the next refresh Hz, wrapping back to the first.
  constexpr void Next() {
    hz_index_ = (hz_index_ + 1) % kMonitorHzOptions.size();
  }

  /// Returns the current refresh Hz, for display.
  [[nodiscard]] constexpr double Current() const {
    return kMonitorHzOptions[hz_index_];
  }

  /// Returns the current refresh period in microseconds.
  ///
  /// The one place the user's Hz choice becomes the period the
  /// timing code works in.
  [[nodiscard]] constexpr impl::MicrosecondsF Period() const {
    return impl::MicrosecondsF{1'000'000.0 / Current()};
  }

 private:
  // Index of current Hz in kMonitorHzOptions
  size_t hz_index_{0u};
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REFRESH_USER_HZ_SELECTION_H_
