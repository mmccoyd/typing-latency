/// Interface to optional RGB LED, which could be NeoPixel or three PWM pins
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_RGB_LED_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_RGB_LED_H_

#include <cstdint>

/// Wrap optional RGB LED. Used to show startup state and any fatal error.
//
// It isn't injected as a dependency as doing that with system/error_out
// would be awkward, and it isn't an involved component nor needed to
// provide feedback in other tests.
//
// Instead, the build environment picks the library that implements it,
// as it does for `Board`.
namespace typing_latency_tester::rgb_led {

/// Initializes the NeoPixel and power, or bare pins.
void Setup(uint32_t color = 0x00'00'00'00u);

/// Colors as WRGB color, such as with 0x00'ff'00'99u.
void Color(uint32_t color);

}  // namespace typing_latency_tester::rgb_led

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_PAL_RGB_LED_H_
