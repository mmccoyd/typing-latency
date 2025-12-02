// Copyright authors at https://github.com/mpflaga/Arduino-MemoryFree
// SPDX-License-identifier: MIT

#include "free_memory.h"

#include "board/board.h"

namespace typing_latency_tester {
namespace impl {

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
  return 32000;  // Dummy value for native builds
#endif
}

void FreeMemorySerialPrint() {
  board.print("Free memory ");
  board.print(FreeMemory());
  board.println(" bytes");
}

}  // namespace impl
}  // namespace typing_latency_tester
