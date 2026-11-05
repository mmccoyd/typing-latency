// Entry to the latency tester on the device. Called by the Arduino sketch.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_TYPING_LATENCY_TESTER_H_
#define TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_TYPING_LATENCY_TESTER_H_

// Links board, pattern list, Hz, buttons, configuration, and outputs.
//
// Use: At global scope in the Arduino sketch .ino.
//
// # Internals
//
// Namespace holds
//
// -   board: BoardArduino to delay, type, and observe brightness
// -   pattern_list: PatternList for the current pattern
// -   refresh_hz: RefreshHz for the currently selected Hz rate
// -   carried_refresh_period: refresh period fitted by an earlier test
//
// ButtonMain creates and disposes of
//
// -   Sampler: to type, sample the latency, and report
//
// Output through instances of WrapArduinoPrint
//
// -   serial_cdc: USB to send the result data to the host
// -   debug_uart: as a low level debug channel
//
namespace typing_latency_tester {

// Setup board, start USB serial, report metrics, set status LED.
void Setup();

// Sample latency with pattern and hz. Type report and send data to host.
void ButtonMainPressed();

// Select next pattern. Type its name.
void ButtonSecondPressed();

// Select next monitor refresh frequency. Type it.
void ButtonThirdPressed();

// Dev tool, built by `kAdcRawCapture`: capture raw ADC bursts of the
// current pattern and send them to the host.
void ButtonAdcCapturePressed();

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_TYPING_LATENCY_TESTER_H_
