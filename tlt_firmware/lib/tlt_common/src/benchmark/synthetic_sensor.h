// A fake-sensor brightness vs time generator, for the fake stream.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_SYNTHETIC_SENSOR_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_SYNTHETIC_SENSOR_H_

#include <algorithm>
#include <cstdint>

#include "data_types.h"

namespace typing_latency_tester {

/// A brightness vs time generator, three-segment, 12-bit, with noise and PWM.
///
/// Provides a level before, a ramp crossing, and a level after and
/// allows uniform noise and a PWM trough.
///
/// Deterministic with nothing stored per read: the noise at a time is a
/// hash of that time and the seed, so a read re-evaluated is the same
/// read. Pass one to `BoardFake::set_read_source`, or wrap it in a lambda
/// for a one-off such as a flagged read.
/// Constexpr, so the boot report's synthetic load can build its reads at
/// compile time.
struct SyntheticSensor {
  /// Level until `step_at`, and from `step_at + rise` on.
  uint16_t before{400};
  uint16_t after{2000};
  /// When the ramp between them starts, and how long it takes; 0 steps.
  impl::SpanUs step_at{0};  // an offset on the sensor timeline
  impl::SpanUs rise{0};
  /// Noise amplitude, uniform in ± this many codes.
  uint16_t noise{0};
  /// Backlight PWM period; 0 is no PWM.
  ///
  /// Each period opens with a trough `pwm_low` long
  /// that takes `pwm_depth` codes off.
  impl::SpanUs pwm_period{0};
  impl::SpanUs pwm_low{0};
  uint16_t pwm_depth{0};
  uint64_t seed{1};

  [[nodiscard]] constexpr uint16_t operator()(impl::Microseconds at) const {
    const uint64_t t = at.count();
    // The level: before, on the ramp, or after
    int64_t level = before;
    if (t >= step_at.count() + rise.count()) {
      level = after;
    } else if (t >= step_at.count()) {
      const int64_t span = static_cast<int64_t>(after) - before;
      level += span * static_cast<int64_t>(t - step_at.count()) /
               static_cast<int64_t>(rise.count());
    }
    // The trough, at the start of each PWM period
    if (pwm_period.count() > 0 && t % pwm_period.count() < pwm_low.count()) {
      level -= pwm_depth;
    }
    // Noise from a hash of the time, so it's fixed per read
    if (noise > 0) {
      const int64_t span = 2 * static_cast<int64_t>(noise) + 1;
      level += static_cast<int64_t>(Mix(t ^ seed) % span) - noise;
    }
    return static_cast<uint16_t>(std::clamp<int64_t>(level, 0, 0x0fff));
  }

 private:
  /// splitmix64's finalizer: a well-mixed 64 bits from any input.
  [[nodiscard]] static constexpr uint64_t Mix(uint64_t x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
  }
};

}  // namespace typing_latency_tester

#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_BENCHMARK_SYNTHETIC_SENSOR_H_
