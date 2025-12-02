/// Send try sending fatal error messages and then hang
///
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_ERROR_OUT_H_
#define TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_ERROR_OUT_H_

namespace typing_latency_tester {

/// Tell user about a fatal error and then hang.
///
/// Falling back to simpler messages if some fail.
///
/// -   Typed message, and
/// -   Serial message, and
/// -   Red blinking (or solid) led
///
/// Structurally separate from board/board.h to stop dependency loops.
///
/// On native platform, prints "Fatal: " plus message and exits.
[[noreturn]] void error_fatal(const char* msg);

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_LIB_TLT_COMMON_SRC_BOARD_ERROR_OUT_H_
