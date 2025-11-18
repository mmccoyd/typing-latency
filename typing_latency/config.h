// Define the pins used for sensor and buttons
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_CONFIG_H_
#define TYPING_LATENCY_CONFIG_H_

// Only one board configurations should be uncommented below.
// Adjust the pin definitions for the board you use and how you wired it.

// RGB LED: PIN_NEOPIXEL is defined by both the
// Adafruit QT Py and Sparkfun ProMicro RP2040 cores,
// so colored LED status should work on both.

// ===
// Adafruit QT Py M0
// 48 MHz 32 bit ATSAMD21E18, 256KB Flash, 32 KB RAM
//
// [Board info](https://www.adafruit.com/product/4600)
// [Guide](https://learn.adafruit.com/adafruit-qt-py)
// [Arduino
// guide](https://learn.adafruit.com/adafruit-qt-py/using-with-arduino-ide)
//
// Compiles with C++11.
constexpr auto kSensorPin = 3;        // A0 to A10, except 4 and 5, like GPIO
constexpr auto kButtonMainPin = 7;    // by the corner
constexpr auto kButtonSecondPin = 9;  // more tucked in, so secondary
#define HAVE_NEOPIXEL

// ===
// Sparkfun Pro Micro RP2040
// 133MHz Dual ARM Cortex-M0+, 16MB Flash, 264KB RAM
//
// [Board info](https://www.sparkfun.com/sparkfun-pro-micro-rp2040.html)
// [Board hookup
// guide](https://learn.sparkfun.com/tutorials/pro-micro-rp2040-hookup-guide)
//
// Arduino setup described in the Adafruit [Arduino RP2040
// guide](https://learn.adafruit.com/rp2040-arduino-with-the-earlephilhower-core/overview)
//
// Board manager: Raspberry Pi Pico/RP2040/RP2350
//
// Compiles with C++17 as the 2040 core's default setting,
//   which will warn of some deprecated usage within the ArduinoLog library,
//   which can be ignored.
// constexpr auto kSensorPin = 26;       // "A0"
// constexpr auto kButtonMainPin = 9;    // by the corner
// constexpr auto kButtonSecondPin = 7;  // more tucked in, so secondary
// #define HAVE_NEOPIXEL

// ===
// Pico 2W RP2350
// 150 MHz Dual Arm Cortex-M33, 4 MB Flash, 520 KB RAM,
//
// https://www.adafruit.com/product/6315
// https://learn.adafruit.com/using-raspberry-pi-pico-pico-2-with-arduino
// LED: green not RGB
//
//  Pins for our wiring
//
//  Side with power:
//  3.3v:  row 5
//  ADCG:  row 8, pin AGND / / physical 33, ADC separate ground
//  ADC1:  row 9, pin ADC1 / GP27 / physical 32
//  Reset: row 11, pin RUN / / physical 30
//  GND: row 13, to bring reset low
//
//  Other side:
//  D   row 16  GP12, button second
//  GND: row 18, for the buttons
//  D   row 19 GP14, button main
//
// constexpr auto kSensorPin = 27;        // "A1"
// constexpr auto kButtonMainPin = 14;    // by the corner
// constexpr auto kButtonSecondPin = 12;  // more tucked in, so secondary

// ====================================
// === System parameters below here ===
// ====================================
// Usually these don't need to be changed to adapt to a new board.

/// Samples that need to be in final brightness range (or past it)
/// to consider that the AB transition was complete
/// at the start of that sequence.
/// So if this is 4, and the samples are AAAAA..BB..BBBB..,
/// then the transition is complete at the third B.
/// Samples are 1 ms apart.
constexpr auto kSamplesNeedToSatisfy = 10;
/// Extra Samples to take past those needed to check for final.
/// This gives a bit longer view of whether the brightness has settled.
constexpr auto kSamplesExtra = 10;

/// USB HID boot protocol
/// The boot protocol is for keyboard use, and thus latency testing,
/// on simple host software, such as the BIOS or the boot loader.
/// Past the boot stage, keyboards normally use the better report protocol.
constexpr auto kUseUsbBootProtocal = false;

#endif  // TYPING_LATENCY_CONFIG_H_
