// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "adc/raw_capture.h"

#include <Adafruit_TinyUSB.h>
#include <Arduino.h>
#include <ArduinoLog.h>

#include <algorithm>
#include <array>
#include <cstdint>

#include "adc/stream.h"
#include "config.h"
#include "data_types.h"
#include "util/hid_times.h"
#include "util/ms_window.h"

namespace typing_latency_tester::adc::raw_capture {

namespace {

/// Reads per burst: 100 ms at 500 kS/s, 100 KB.
/// Sized to one read when the capture isn't built, so releases carry no
/// buffer.
constexpr size_t kBurstReads = kAdcRawCapture ? 50'000 : 1;
/// Raw reads, bit 15 set where the ADC flagged a conversion error.
std::array<uint16_t, kBurstReads> burst;

/// Settling time after typing, before an A or B burst.
constexpr impl::Milliseconds kSettle{300};
/// Lead of the transition burst's start before typing B.
constexpr impl::Milliseconds kTransitionLead{10};
/// Pause before and after the whole capture, as `Baseline` uses.
constexpr impl::Milliseconds kDelayToSee{400};
/// Wait past the 100 ms burst before giving up on the stream.
constexpr impl::Microseconds kBurstTimeout{500'000};
/// Pause between pumps of a burst: a sub-sample's worth of reads, so each
/// pump copies about 25 rather than polling the ring at a few MHz, while
/// the 16 ms ring stays all margin.
constexpr impl::Microseconds kPumpPause{50};

/// Pause by spinning on the clock, not `sleep_us`, whose alarm path is a
/// suspect in a 16 ms stall of the pump seen once on a Tiny 2040.
void PausePump(Board& board) {
  const auto until = board.micros() + kPumpPause;
  while (board.micros() < until) {
  }
}

/// How a burst ended.
struct BurstEnd {
  /// The stream's FIFO overflowed: reads were lost and indices shifted.
  bool over;
  /// The ring overwrote reads before they were copied: the CPU was away
  /// longer than the ring covers.
  bool lapped;
  /// The stream stopped delivering; the reads are partial.
  bool timeout;
  /// The most reads one pump found waiting, and the read of the burst
  /// it happened at: the longest the pump was away, and when.
  size_t max_gap_reads;
  size_t max_gap_at;
};

/// A burst copied out of the stream's ring as its reads land.
///
/// The stream runs regardless; a burst is just a span of its indices,
/// pumped into `burst` while the CPU is free so the ring never laps it.
class Burst {
 public:
  /// Begin with the next read to land.
  Burst() : first_(stream::Newest() + 1) {}

  /// Index of the burst's first read.
  [[nodiscard]] stream::Index First() const { return first_; }

  /// Copy what has landed since the last pump.
  /// True once the burst is whole, or lapped, since the rest is gone.
  bool Pump() {
    const auto copied = stream::Copy(first_ + copied_, burst.size() - copied_,
                                     &burst[copied_]);
    if (!copied.has_value()) {
      lapped_ = true;  // the ring overwrote part of the span
    } else {
      if (*copied > max_gap_reads_) {
        max_gap_reads_ = *copied;
        max_gap_at_ = copied_;
      }
      copied_ += *copied;
    }
    return lapped_ || copied_ == burst.size();
  }

  /// Pump for `duration`, in place of a plain delay.
  void PumpFor(Board& board, impl::Milliseconds duration) {
    const auto start_us = board.micros();
    while (board.micros() - start_us < duration) {
      Pump();
      PausePump(board);
    }
  }

  /// Pump until the burst is whole or the timeout, and report how it ended.
  BurstEnd Finish(Board& board) {
    const auto start_us = board.micros();
    bool timeout = false;
    while (!Pump()) {
      if (board.micros() - start_us > kBurstTimeout) {
        Log.errorln("ADC capture: stream stalled, %u of %u copied, laps %u",
                    copied_, burst.size(), stream::Laps());
        timeout = true;
        break;
      }
      PausePump(board);
    }
    return {stream::Overflowed(), lapped_, timeout, max_gap_reads_,
            max_gap_at_};
  }

 private:
  stream::Index first_;
  size_t copied_{0};
  bool lapped_{false};
  size_t max_gap_reads_{0};
  size_t max_gap_at_{0};
};

/// Type keys, returning the first key's times, as `Sampler` does.
HidTimes TypeTimed(Board& board, const KeySeq& keys) {
  bool is_first = true;
  HidTimes first;
  for (const auto& k : keys) {
    const HidTimes times = board.Type(k);
    if (is_first) {
      first = times;
      is_first = false;
    }
  }
  return first;
}

/// Print the buffer as one hex string, four lowercase digits per read.
void PrintReadsHex(TltPrint& cdc) {
  constexpr char kDigits[] = "0123456789abcdef";
  // Chunks keep each print call short of the CDC buffer
  constexpr size_t kChunkReads = 64;
  char chunk[kChunkReads * 4 + 1];

  for (size_t i = 0; i < burst.size(); i += kChunkReads) {
    size_t n = 0;
    for (size_t j = i; j < burst.size() && j < i + kChunkReads; ++j) {
      const uint16_t read = burst[j];
      chunk[n++] = kDigits[(read >> 12) & 0xf];
      chunk[n++] = kDigits[(read >> 8) & 0xf];
      chunk[n++] = kDigits[(read >> 4) & 0xf];
      chunk[n++] = kDigits[read & 0xf];
    }
    chunk[n] = '\0';
    cdc.print(chunk);
  }
}

/// What one burst saw, beyond the reads in `burst`.
struct BurstInfo {
  const char* kind;
  stream::Index first;
  BurstEnd end;
  /// Transition burst only: micros() before typing B, and B's first key.
  bool has_press;
  impl::Microseconds type_pre_us;
  HidTimes press;
};

/// Send one `adc_raw` document: metadata, then the reads.
void SendBurst(TltPrint& cdc, const Pattern& pattern, const BurstInfo& info) {
  cdc.print(R"({"type": "adc_raw", "tester_board": ")");
  cdc.print(kBoardName);
  cdc.print(R"(", "firmware_version": ")");
  cdc.print(kFirmwareVersion);
  cdc.print(R"(", "pattern": ")");
  cdc.print(pattern.name);
  cdc.print(R"(", "burst": ")");
  cdc.print(info.kind);
  // Read i landed at start_us + i × read_us
  cdc.print(R"(", "clkdiv": 0, "read_us": 2, "start_us": )");
  cdc.printU64(stream::TimeOf(info.first).count());
  cdc.print(R"(, "start_index": )");
  cdc.printU64(info.first);

  // The transition's timing, in the fields `Sampler` reports
  if (info.has_press) {
    cdc.print(R"(, "type_pre_us": )");
    cdc.printU64(info.type_pre_us.count());
    cdc.print(R"(, "hid_press_que_timestamp_us": )");
    cdc.printU64(info.press.press_us.count());
    cdc.print(R"(, "hid_press_ack_from_press_us": )");
    cdc.printU64(info.press.press_ack_delay_us.count());
  }

  cdc.print(R"(, "over": )");
  cdc.print(info.end.over ? "true" : "false");
  cdc.print(R"(, "lapped": )");
  cdc.print(info.end.lapped ? "true" : "false");
  cdc.print(R"(, "timeout": )");
  cdc.print(info.end.timeout ? "true" : "false");
  cdc.print(R"(, "count": )");
  cdc.printU64(burst.size());
  cdc.print(R"(, "reads": ")");
  PrintReadsHex(cdc);
  cdc.println("\"}");
  cdc.flush();
}

/// Longest wait for the CDC buffer to empty after a burst's send.
constexpr impl::Microseconds kDrainTimeout{1'000'000};

/// Wait for the CDC buffer to empty, pumping TinyUSB as `Type` does.
/// Typing then never overlaps a CDC transfer still in flight;
/// after a burst, a 2040 has hung in the next `Type` with the send's
/// last 158 bytes never reaching the host.
void DrainCdc(Board& board, TltPrint& cdc) {
  const auto start_us = board.micros();
  while (cdc.availableForWrite() < CFG_TUD_CDC_TX_BUFSIZE) {
    TinyUSBDevice.task();
    if (board.micros() - start_us > kDrainTimeout) {
      Log.errorln("ADC capture: CDC drain timeout, %d free of %d",
                  cdc.availableForWrite(), CFG_TUD_CDC_TX_BUFSIZE);
      return;
    }
  }
  Log.noticeln("ADC capture: CDC drained in %u us",
               static_cast<uint32_t>((board.micros() - start_us).count()));
}

/// Log the stream's time base against the clock: the newest read's time
/// by index arithmetic minus micros() now, which should sit within a few
/// µs of zero for as long as the stream runs. Drift here means the pairing
/// or the shared-crystal assumption is wrong.
void LogTimeBase(Board& board) {
  const stream::Index newest = stream::Newest();
  const int64_t skew_us =
      stream::TimeOf(newest).count() - board.micros().count();
  Log.noticeln("ADC stream: index %u, laps %u, index time minus micros %d us",
               static_cast<uint32_t>(newest), stream::Laps(),
               static_cast<int32_t>(skew_us));
}

/// Log a burst's end to the debug UART, send it to the host, and drain.
void LogAndSend(Board& board, TltPrint& cdc, const Pattern& pattern,
                const BurstInfo& info) {
  Log.noticeln("ADC capture: burst %s done, over %T lapped %T timeout %T",
               info.kind, info.end.over, info.end.lapped, info.end.timeout);
  // The pump's longest absence, in the stream's 2 µs reads
  Log.noticeln("ADC capture: longest pump gap %u us, at %u ms into the burst",
               static_cast<uint32_t>(info.end.max_gap_reads *
                                     stream::kReadPeriod.count()),
               static_cast<uint32_t>(info.end.max_gap_at *
                                     stream::kReadPeriod.count() / 1000));
  LogTimeBase(board);
  SendBurst(cdc, pattern, info);
  Log.noticeln("ADC capture: burst %s sent", info.kind);
  DrainCdc(board, cdc);
}

/// Ms windows reduced for timing, and how far back they start: well
/// inside the ring's 16 ms, so the reads are there and nothing blocks.
constexpr uint32_t kTimedWindows = 8;
constexpr impl::Microseconds kTimedLead{10'000};

void TimeReduceParts(Board& board, impl::Microseconds reference);

/// Time `ReduceMs` on the ms just streamed and log the spread to the
/// UART, against the budget in the notes' `reduction_cost.md`. The
/// reduction has no caller in a test yet, so this is where it's measured;
/// the copy out of the ring is included and is a small part.
void TimeReduce(Board& board) {
  const impl::Microseconds reference = board.micros() - kTimedLead;
  uint32_t min_us = UINT32_MAX;
  uint32_t max_us = 0;
  uint32_t sum_us = 0;
  Brightness median{0};
  for (uint32_t n = 0; n < kTimedWindows; ++n) {
    const auto start_us = board.micros();
    const auto window = ReduceMs(board, reference, n);
    const auto took_us =
        static_cast<uint32_t>((board.micros() - start_us).count());
    if (!window.has_value()) {
      Log.warningln("ADC capture: ReduceMs %u failed, error %d", n,
                    static_cast<int>(window.error()));
      return;
    }
    min_us = std::min(min_us, took_us);
    max_us = std::max(max_us, took_us);
    sum_us += took_us;
    median = window->sample.Median();
  }
  // The last window's median says the reads were real, at the burst's level
  Log.noticeln("ADC capture: ReduceMs x%u: min %u, mean %u, max %u us, "
               "last median %d",
               kTimedWindows, min_us, sum_us / kTimedWindows, max_us,
               median.value());
  TimeReduceParts(board, reference);
}

/// Split the cost: the copy out of the ring alone, then `Reduce` on those
/// reads, on a flat window, and on an all-flagged one. Flat has no walks
/// and no tail inserts, so it's the clear and the binning; all-flagged
/// bins nothing and takes every fallback, so it's the clear and the loop.
/// Each `Reduce` is run twice and the second timed, past any cache misses.
void TimeReduceParts(Board& board, impl::Microseconds reference) {
  constexpr impl::Microseconds kMillisecond{1'000};
  static std::array<uint16_t, kReadsPerMs> reads;
  const auto start_us = board.micros();
  const auto copied =
      board.CopyReads(reference - kMillisecond / 2, reads.size(), reads.data());
  const auto copy_us =
      static_cast<uint32_t>((board.micros() - start_us).count());
  if (!copied.has_value()) {
    Log.warningln("ADC capture: CopyReads for the parts failed, error %d",
                  static_cast<int>(copied.error()));
    return;
  }
  const auto time_twice = [&board](const char* kind) {
    Reduce(reads, impl::Microseconds{0});
    const auto from_us = board.micros();
    const auto window = Reduce(reads, impl::Microseconds{0});
    const auto took_us =
        static_cast<uint32_t>((board.micros() - from_us).count());
    Log.noticeln("ADC capture: Reduce %s: %u us, median %d", kind, took_us,
                 window.sample.Median().value());
  };
  Log.noticeln("ADC capture: CopyReads: %u us", copy_us);
  // A bare pass over the reads, counting the flagged, for the cost of one
  // visit to all 500 on this chip; `volatile` keeps it from being folded
  const auto visit_from_us = board.micros();
  volatile uint32_t flagged = 0;
  for (const uint16_t read : reads) {
    if ((read & 0x8000) != 0) {
      flagged = flagged + 1;
    }
  }
  Log.noticeln("ADC capture: visit 500: %u us, %u flagged",
               static_cast<uint32_t>((board.micros() - visit_from_us).count()),
               static_cast<uint32_t>(flagged));
  time_twice("data");
  reads.fill(600);
  time_twice("flat");
  reads.fill(0x8000);
  time_twice("flagged");
}

/// Burst on a settled screen, time the reduction on its tail, then send it.
void SteadyBurst(Board& board, TltPrint& cdc, const Pattern& pattern,
                 const char* kind) {
  board.delay(kSettle);
  Log.noticeln("ADC capture: burst %s start", kind);
  Burst reads;
  BurstInfo info{kind, reads.First(), {}, false, {}, {}};
  info.end = reads.Finish(board);
  TimeReduce(board);
  LogAndSend(board, cdc, pattern, info);
}

}  // namespace

void Run(Board& board, TltPrint& cdc, const Pattern& pattern) {
  Log.noticeln("ADC capture: start, pattern %s", pattern.name);
  if (!stream::Started()) {
    Log.warningln("ADC capture: stream not started at boot; starting now");
    stream::Start();
  }
  if (stream::Overflowed()) {
    Log.warningln("ADC capture: stream overflowed before this capture");
    stream::Repair();
  }

  // Clear and set up A, as `Baseline` and `Sampler` do
  board.Type(pattern.clear_and_at_sensor);
  board.delay(kDelayToSee);
  board.Type(pattern.a_from_sensor);
  board.Type(pattern.b_from_a);
  board.Type(pattern.a_from_b);

  // Steady A, then steady B
  SteadyBurst(board, cdc, pattern, "a");
  board.Type(pattern.b_from_a);
  SteadyBurst(board, cdc, pattern, "b");

  // Back to A, settle, and start the burst just before typing B, so the
  // transition lands inside it. The ring covers the typing's ack waits,
  // pumped either side of them; `lapped` says if it didn't.
  board.Type(pattern.a_from_b);
  board.delay(kSettle);
  Log.noticeln("ADC capture: burst ab start");
  Burst reads;
  BurstInfo info{"ab", reads.First(), {}, true, {}, {}};
  reads.PumpFor(board, kTransitionLead);
  info.type_pre_us = board.micros();
  info.press = TypeTimed(board, pattern.b_from_a);
  info.end = reads.Finish(board);
  LogAndSend(board, cdc, pattern, info);

  // Return to center
  board.Type(pattern.a_from_b);
  board.Type(pattern.sensor_from_a);
  board.delay(kDelayToSee);
  Log.noticeln("ADC capture: end");
}

}  // namespace typing_latency_tester::adc::raw_capture
