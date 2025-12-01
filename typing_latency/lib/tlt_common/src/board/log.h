// Wrap Log library
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_LOG_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_LOG_H_

#include <cstdint>

namespace typing_latency_tester {

/// Wrapper around a log library
namespace log {
void notice(const char* msg);
void notice(const char* msg, int32_t a, int32_t b);
void noticeln(const char* msg);

void trace(const char* msg);
void trace(const char* msg, int32_t a, int32_t b);
void traceln(const char* msg);
};  // namespace log

}  // namespace typing_latency_tester

#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_LOG_H_
