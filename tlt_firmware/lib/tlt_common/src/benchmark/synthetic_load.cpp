// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// How it's wired:
// -   Each scenario's 16 ms of reads is built at compile time into flash
//     from a `SyntheticSensor`, then copied untimed into a RAM fake ring
//     the real ring's size, so a span lands on the slot, and the word
//     alignment, it would on the device.
// -   `FakeRingBoard` serves `CopyReads` from that ring at once, never
//     waiting, takes time from the real board, and never types. So the time
//     from one call to the next is one ms's whole cost: the copy,
//     `Reduce`, the array's store, and the crossing tracker, with the real
//     stream's DMA and the interrupts running as they do in a test.
// -   A scenario repeats every 16 ms, as the ring does; the step comes
//     back down at the wrap, after the crossing is confirmed.
// -   Each scenario runs twice, its spans starting on an even read and on
//     an odd one, since the copy's fast path takes word-aligned spans only.

#include "benchmark/synthetic_load.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <tuple>

#include "benchmark/fake_ring_board.h"
#include "benchmark/stats.h"
#include "benchmark/synthetic_sensor.h"
#include "sample/ms_window.h"
#include "sample/sample_array.h"
#include "sample/util.h"

namespace typing_latency_tester::impl {

namespace {

/// A scenario's reads, read i at i read periods.
constexpr RingReads Prebuild(const SyntheticSensor& sensor) {
  RingReads reads{};
  for (size_t i = 0; i < reads.size(); ++i) {
    reads[i] = sensor(kReadPeriod * i);
  }
  return reads;
}

// The scenarios, in 12-bit codes. The rises start 2.5 ms into the ring,
// 2 ms past the reference, and every crossing confirms well inside the
// ring's 16 ms.

/// Steady with light noise, a goal it never reaches: the array fills.
constexpr SyntheticSensor Steady() {
  SyntheticSensor s;
  s.before = 1200;
  s.after = 1200;
  s.noise = 3;
  return s;
}

/// A 100 Hz LCD's rise, 4 ms.
constexpr SyntheticSensor Ramp() {
  SyntheticSensor s;
  s.before = 400;
  s.after = 2000;
  s.step_at = SpanUs{2'500};
  s.rise = SpanUs{4'000};
  s.noise = 3;
  return s;
}

/// The ramp under a dimmed backlight's PWM.
///
/// Deep 400 μs troughs, three to the ring so the wrap keeps the phase,
/// 183 Hz against the Dell's 180.
constexpr SyntheticSensor Pwm() {
  SyntheticSensor s = Ramp();
  s.pwm_period = SpanUs{5'461};
  s.pwm_low = SpanUs{400};
  s.pwm_depth = 1000;
  return s;
}

/// A display five times faster.
///
/// A 1 ms rise over nearly the full range, heavy noise,
/// every coarse bin dirtied in the rising ms.
constexpr SyntheticSensor Fast() {
  SyntheticSensor s;
  s.before = 100;
  s.after = 4000;
  s.step_at = SpanUs{2'500};
  s.rise = SpanUs{1'000};
  s.noise = 20;
  return s;
}

// In flash, 16 KB each
constexpr RingReads kSteadyReads = Prebuild(Steady());
constexpr RingReads kRampReads = Prebuild(Ramp());
constexpr RingReads kPwmReads = Prebuild(Pwm());
constexpr RingReads kFastReads = Prebuild(Fast());

struct Scenario {
  std::string_view name;
  const RingReads* reads;
  /// The goal in codes: 2/3 of the way from A to B's floor.
  int32_t goal;
};

constexpr std::array<Scenario, 4> kScenarios{{
    {.name = "steady", .reads = &kSteadyReads, .goal = 4095},
    {.name = "ramp  ", .reads = &kRampReads, .goal = 400 + 1600 * 2 / 3},
    {.name = "pwm   ", .reads = &kPwmReads, .goal = 400 + 600 * 2 / 3},
    {.name = "fast  ", .reads = &kFastReads, .goal = 100 + 3900 * 2 / 3},
}};

/// The fake ring.
///
/// The copy's fast path and the SRAM banks both go by word address,
/// so word alignment and the bank stripe are what match the real ring.
/// The real ring's 16 KB alignment is for the DMA's wrap,
/// which this needs not.
alignas(64) constinit RingReads fake_ring{};

/// Returns the reference time that sets the parity of the spans' first read.
///
/// Ms n's window starts at reference + n ms - 0.5 ms,
/// read 500 n from the reference's parity:
/// spans start on an even read, or an odd one when `odd`.
constexpr Microseconds Reference(bool odd) {
  return Microseconds{500} + (odd ? kReadPeriod : SpanUs{0});
}

/// Times `Reduce`'s two halves apart and prints the split line.
///
/// Covers the `windows` a run took, on the reads still in the fake ring.
/// Each window is copied untimed first; the halves work on that copy, so
/// the span's alignment doesn't reach them.
void PrintSplit(Board& board, const Scenario& scenario, Microseconds reference,
                uint32_t windows, TltPrint& out) {
  FakeRingBoard fake(board, fake_ring);
  Stats histogram;
  Stats subs;
  std::array<uint16_t, kReadsPerMs> reads;
  // A sink for the results, so the halves' work can't be dropped as unused
  [[maybe_unused]] volatile int32_t sink = 0;
  // Copy reads,
  for (uint32_t n = 0; n < windows; ++n) {
    // Get data. Start timestamp; windows are 1 ms, centered on n ms.
    const Microseconds start = reference + SpanMs{n} - SpanUs{500};
    std::ignore = fake.CopyReads(start, reads);
    const Microseconds t0 = board.micros();
    // Time median mad
    const MsStats stats = MedianMad(reads);
    const Microseconds t1 = board.micros();
    // Time subsamples
    const auto sub_samples = SubSamples(reads, stats.median);
    const Microseconds t2 = board.micros();
    // Tally. Sink results
    histogram.Add(std::chrono::duration_cast<SpanUs>(t1 - t0));
    subs.Add(std::chrono::duration_cast<SpanUs>(t2 - t1));
    sink = stats.mad.value() + sub_samples[0].value();
  }

  out.print(R"(    "Synthetic )");
  out.print(scenario.name);
  out.print(R"(, split: ms histogram; subsamples min mean max μs":  ")");
  histogram.Print(out);
  out.print("; ");
  subs.Print(out);
  out.println("\",");
}

/// Runs the scenario, prints its line, and returns the windows the run took.
///
/// Its spans start on an even read, or an odd one when `odd`.
uint32_t RunOne(Board& board, const Scenario& scenario, bool odd,
                TltPrint& out) {
  fake_ring = *scenario.reads;
  FakeRingBoard fake(board, fake_ring);

  const Microseconds reference = Reference(odd);

  // The staging went through the flash cache: warm it again, untimed
  std::ignore = ReduceMs(fake, reference, 0);
  fake.Reset();

  auto array = SampleArrayLarge();
  array.Fill(fake, reference, SubSampleFromCodes(RawBright{scenario.goal}),
             Direction::kIncrease);
  fake.Close();

  out.print(R"(    "Synthetic )");
  out.print(scenario.name);
  out.print(odd ? ",   odd" : ",  even");  // spaced to line up with split
  out.print(R"(: per ms, copy min mean max μs; ms latency": ")");
  fake.per_ms().Print(out);
  out.print("; ");
  fake.copy().Print(out);
  out.print("; ");
  out.print(static_cast<uint32_t>(array.samples_cnt_));
  out.print(" ");
  // Every scenario crosses its goal; a 0 here says one didn't
  out.print(array.latency().span.value_or(impl::SpanMs{0}).count());
  out.println("\",");
  return static_cast<uint32_t>(array.samples_cnt_);
}

}  // namespace

void RunSyntheticLoad(Board& board, TltPrint& out) {
  for (const auto& scenario : kScenarios) {
    // The split runs over the even run's windows, on the reads the odd
    // run left in the ring, the same scenario's
    const uint32_t even_windows = RunOne(board, scenario, false, out);
    std::ignore = RunOne(board, scenario, true, out);
    PrintSplit(board, scenario, Reference(false), even_windows, out);
  }
}

}  // namespace typing_latency_tester::impl
