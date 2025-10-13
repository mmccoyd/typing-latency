// Define the pins used for sensor and buttons
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_CONFIG_H_
#define TYPING_LATENCY_CONFIG_H_

// Board specifics: Begin

// All but one of the below board configurations should be commented out

// QT Py M0
// Needs AdaFruit board manager url and core added
const auto kSensorPin = 3;        // A0 to A10, except 4 and 5, matching GPIO
const auto kButtonMainPin = 7;    // by the corner
const auto kButtonSecondPin = 9;  // more tucked in, so secondary

// Trinket M0
// const auto kSensorPin = A3;  // A0 to A4, miss-matched with GPIO pin #'s
// const auto kButtonMainPin = 2;

// Board specifics: End

#endif  // TYPING_LATENCY_CONFIG_H_
