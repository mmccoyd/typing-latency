// Helper to send YAML document messages to host
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_MESSAGE_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_MESSAGE_H_

namespace typing_latency_tester {

/// Send 'pre_start' YAML message to host over serial
void SendMsgPreStart();

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_UTIL_MESSAGE_H_
