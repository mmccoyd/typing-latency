// Define the pins used for sensor and buttons
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_CONFIG_H_
#define TYPING_LATENCY_CONFIG_H_

// Only one board configurations should be uncommented below.
// Adjust the pin definitions for the board you use and how you wired it.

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
constexpr auto kSensorPin = 3;      // A0 to A10, except 4 and 5, matching GPIO
constexpr auto kButtonMainPin = 7;  // by the corner
constexpr auto kButtonSecondPin = 9;  // more tucked in, so secondary

// ===
// Adafruit Trinket M0
// 48 MHz 32 bit ATSAMD21E18, 256KB Flash, 32 KB RAM  (same as QT Pi M0)
//
// [Board info](https://www.adafruit.com/product/3500)
// [Board
// pinout](https://learn.adafruit.com/adafruit-trinket-m0-circuitpython-arduino/pinouts)
//
// Compiles with C++11.
// constexpr auto kSensorPin = 3;        // second from end by reset
// constexpr auto kButtonMainPin = 2;    // second from end by 3v
// constexpr auto kButtonSecondPin = 0;  // third from end by 3v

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

// ====================================
// === System parameters below here ===
// ====================================
// Usually these don't need to be changed to adapt to a new board.

/// Samples that need to be in final brightness range (or past it)
/// to consider that the AB transition was complete
/// at the start of that sequence.
/// So if this is 4, and the samples are AAAAAxxBBxxBBBBxx,
/// then the transition is complete at the third B.
/// Samples are 1 ms apart.
constexpr auto kSamplesNeedToSatisfy = 10;
/// Extra Samples to take past those needed to check for final.
/// This gives a bit longer view of whether the brightness has settled.
constexpr auto kSamplesExtra = 10;

#endif  // TYPING_LATENCY_CONFIG_H_
