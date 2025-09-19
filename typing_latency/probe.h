#ifndef TYPING_LATENCY_PROBE_H_
#define TYPING_LATENCY_PROBE_H_

#include "pattern.h"
#include "util.h"

// The pattern we will sample with, with min max ranges of its two patterns.
struct Probe {
  // Create with best pattern for sensor and screen.
  static Probe Create(int sensor_pin);

  const Pattern *pattern;
  const MinMax min_max_a;
  const MinMax min_max_b;

  Probe(MinMax min_max_a, MinMax min_max_b, Pattern *pattern)
      : min_max_a(min_max_a), min_max_b(min_max_b), pattern(pattern) {}
};

#endif // TYPING_LATENCY_PROBE_H_
