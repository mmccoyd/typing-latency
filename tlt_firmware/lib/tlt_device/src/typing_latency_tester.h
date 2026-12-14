// Entry to the latency tester on the device. Called by the Arduino sketch.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT
//
// Its functions define board setup and the actions of four buttons.
//
// State shared by its functions, reset on board reset:
//
// -   A BoardArduino to delay, type, and observe brightness
// -   A PatternsActive for the current pattern, which ButtonSecond advances
// -   A UserHzSelection for the selected rate, which ButtonThird advances
// -   A refresh period from an earlier test's fit at the selected Hz.
//     ButtonThird clears it, as a fit belongs to one Hz.
//
// Output goes through two WrapArduinoPrint:
//
// -   USB CDC, for the result data to the host
// -   UART, for low level debug logging

#ifndef TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_TYPING_LATENCY_TESTER_H_
#define TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_TYPING_LATENCY_TESTER_H_

namespace typing_latency_tester {

/// Sets up board, starts USB serial, reports metrics, and sets status LED.
void Setup();

/// Samples latency, types the report, and sends data to the host.
///
/// Uses the current pattern, the selected Hz, and the earlier fit period.
/// It replaces that period with the run's own fit if the run's is good enough.
/// Creates and disposes of a `Sampler` per test.
void ButtonMainPressed();

/// Selects next pattern and types its name.
void ButtonSecondPressed();

/// Selects next monitor refresh Hz, types it, and clears the earlier fit.
void ButtonThirdPressed();

/// Runs the dev slot's tool.
///
/// When `kAdcRawCapture` builds the ADC raw capture, sends raw bursts of
/// the current pattern to the host; with no tool built, only logs.
void ButtonDevPressed();

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_TYPING_LATENCY_TESTER_H_
