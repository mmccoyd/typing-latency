// Define the pins used for sensor and buttons
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_HOST_SRC_CONFIG_H_
#define TYPING_LATENCY_LIB_TLT_HOST_SRC_CONFIG_H_

// ================================
// === Board pin configuration  ===
// ================================

constexpr auto kBoardName = "Development host native environment";

// Fake pin values for Native testing build.

constexpr auto kSensorPin = 3;
constexpr auto kButtonMainPin = 7;
constexpr auto kButtonSecondPin = 9;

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
constexpr auto kSamplesExtra = 40;

/// USB HID boot protocol
/// The boot protocol is for keyboard use, and thus latency testing,
/// on simple host software, such as the BIOS or the boot loader.
/// Past the boot stage, keyboards normally use the better report protocol.
constexpr auto kUseUsbBootProtocal = false;

#endif  // TYPING_LATENCY_LIB_TLT_HOST_SRC_CONFIG_H_
