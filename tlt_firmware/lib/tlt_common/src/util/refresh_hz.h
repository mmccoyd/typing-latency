// Manage monitor refresh rate selection.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_REFRESH_HZ_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_REFRESH_HZ_H_

#include "config.h"
#include "data_types.h"

namespace typing_latency_tester {

/// User selection of assumed monitor refresh Hz
///
/// Selection is from among those in kMonitorHzOptions in `config.h`.
/// Which has at least one element, and whose elements are positive numeric.
class RefreshHz {
 public:
  /// Select the next refresh Hz, wrapping back to the first.
  void Next() { hz_index_ = (hz_index_ + 1) % kMonitorHzOptions.size(); }

  /// Return the current refresh Hz, for display.
  [[nodiscard]] double Current() const { return kMonitorHzOptions[hz_index_]; }

  /// Return the current refresh interval in microseconds.
  ///
  /// The one place the user's Hz choice becomes the interval the
  /// timing code works in.
  [[nodiscard]] impl::MicrosecondsF Interval() const {
    return impl::MicrosecondsF{1'000'000.0 / Current()};
  }

 private:
  // Index of current Hz in kMonitorHzOptions
  size_t hz_index_{0u};
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_UTIL_REFRESH_HZ_H_
