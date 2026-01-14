/// Wrap optional RGB LED NeoPixel and its conditional includes
//
// In separate files just to remove the conditional
// compilation clutter from the main board file.
//
// On native platform does nothing.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_RGB_LED_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_RGB_LED_H_

#include <cstdint>

namespace typing_latency_tester {

/// Wrap optional RGB LED. Used to show startup state and any fatal error.
//
// It isn't injected as a dependency as doing that with system/error_out
// would be awkward, and it isn't an involved component nor needed to
// provide feedback in other tests.
//
// Instead, for testing it is backed by real and fake versions of
// `Adafruit_NeoPixel.h`. With the fake one doing some mock tests.
namespace rgb_led {

/// Init the pixel
void Setup(uint32_t color = 0x00000000u);

/// Color as WGRB color. Such as with 0x00ff0099u
void Color(uint32_t color);

}  // namespace rgb_led
}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_RGB_LED_H_
