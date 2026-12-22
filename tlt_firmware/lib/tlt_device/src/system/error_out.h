// Try sending fatal error messages and then hang.
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_SYSTEM_ERROR_OUT_H_
#define TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_SYSTEM_ERROR_OUT_H_

namespace typing_latency_tester {

/// Tells user about a fatal error and then hangs.
///
/// Tries each output in turn, the simplest first,
/// so one that fails doesn't cost the ones before it.
///
/// -   Red solid LED, then
/// -   Debug UART message, then
/// -   USB serial message
///
/// It doesn't type anything,
/// as the tester promises to only type on user request
/// and typing mid-error might not be safe or expected.
///
/// `msg` should have neither internal quotes nor backslashes,
/// as it's sent to the host inside a JSON string.
///
/// The CDC serial message is JSON, but isn't defined by the protocol.
[[noreturn]] void ErrorFatal(const char* msg);

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_SYSTEM_ERROR_OUT_H_
