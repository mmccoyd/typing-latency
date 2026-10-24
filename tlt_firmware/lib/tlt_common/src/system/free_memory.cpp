// Copyright authors at https://github.com/mpflaga/Arduino-MemoryFree
// SPDX-License-Identifier: MIT

#include "system/free_memory.h"

namespace typing_latency_tester::impl {

#ifdef __arm__
// should use uinstd.h to define sbrk but Due causes a conflict
extern "C" char* sbrk(int incr);
#else   // __ARM__
extern char* __brkval;
#endif  // __arm__

int FreeMemory() {
#ifdef ARDUINO

  char top;
#ifdef __arm__
  return &top - reinterpret_cast<char*>(sbrk(0));
#elif defined(CORE_TEENSY) || (ARDUINO > 103 && ARDUINO != 151)
  return &top - __brkval;
#else   // __arm__
  return __brkval ? &top - __brkval : &top - __malloc_heap_start;
#endif  // __arm__

#else
  return 32'000;  // Dummy value for native builds
#endif
}

void FreeMemoryPrint(TltPrint& out) {
  out.print("    \"Free memory bytes\": ");
  out.print(static_cast<int32_t>(FreeMemory()));
}

}  // namespace typing_latency_tester::impl
