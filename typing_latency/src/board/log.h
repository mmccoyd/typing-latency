// Wrap Log library
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#ifndef TYPING_LATENCY_SRC_BOARD_LOG_H_
#define TYPING_LATENCY_SRC_BOARD_LOG_H_

#include <cstdint>

namespace typing_latency_tester {
namespace impl {

/// Wrapper around a log library
class Log {
 public:
  void notice(const char* msg);
  void notice(const char* msg, int32_t a, int32_t b);
  void noticeln(const char* msg);

  void trace(const char* msg);
  void trace(const char* msg, int32_t a, int32_t b);
  void traceln(const char* msg);
};

}  // namespace impl

extern impl::Log log;

}  // namespace typing_latency_tester
#endif  // TYPING_LATENCY_SRC_BOARD_LOG_H_
