// Wrap RGB LED if we have one
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_SYSTEM_LED_H_
#define TYPING_LATENCY_SRC_SYSTEM_LED_H_

namespace typing_latency_tester {
namespace impl {

/// Wrapper around a RGB LED
class Led {
 public:
  /// Color as "Working at startup"
  void color_starting();

  // void color_no_serial();

  /// Color as "Setup done"
  void color_ready();

  // RGB colors (as hex white, red, green, blue)

  /// Starting color: Orange
  static const auto RGB_START = 0x00100800U;
  /// Ready color: Green
  static const auto RGB_SETUP_DONE = 0x00000300U;
};

}  // namespace impl

extern impl::Led led;

}  // namespace typing_latency_tester

#endif  // TYPING_LATENCY_SRC_SYSTEM_LED_H_
