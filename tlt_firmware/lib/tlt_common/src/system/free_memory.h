// Free memory remaining between stack and heap.
//
// From http://www.arduino.cc/cgi-bin/yabb2/YaBB.pl?num=1213583720/15
// ...written by user "mem".
//
// Copyright authors at https://github.com/mpflaga/Arduino-MemoryFree
// hash 0083982s3 Jun 2, 2023
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SYSTEM_FREE_MEMORY_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SYSTEM_FREE_MEMORY_H_

#include "pal/print.h"


namespace typing_latency_tester::impl {

/// Returns number of bytes free between stack and heap.
[[nodiscard]] int FreeMemory();

/// Prints free memory as JSON key/value pair to out argument.
void FreeMemoryPrint(TltPrint& out);

} // namespace typing_latency_tester::impl

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_SYSTEM_FREE_MEMORY_H_
