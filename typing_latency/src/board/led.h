// Wrap RGB LED if we have one
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_BOARD_LED_H_
#define TYPING_LATENCY_SRC_BOARD_LED_H_

#include <cstdint>

namespace typing_latency_tester {
namespace impl {

/// Wrapper around a RGB LED
class Led {
 public:
  /// Configure NeoPixel pin for output
  bool begin();

  /// Color as WGRB color. Such as with 0x00ff0099U
  void Color(uint32_t color);

  /// Color as "Working at startup"
  void color_starting() { Color(RGB_START); }

  /// Color as "Setup done"
  void color_ready() { Color(RGB_SETUP_DONE); }

  // void color_no_serial();

  // RGB colors (as hex white, red, green, blue)

  /// Starting color: Orange
  static const auto RGB_START = 0x00100800U;
  /// Ready color: Green
  static const auto RGB_SETUP_DONE = 0x00000300U;
};

}  // namespace impl

extern impl::Led led;

}  // namespace typing_latency_tester

#endif  // TYPING_LATENCY_SRC_BOARD_LED_H_
