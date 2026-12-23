// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "adc/raw_capture.h"

#include <Adafruit_TinyUSB.h>
#include <Arduino.h>
#include <ArduinoLog.h>

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

#include "adc/stream.h"
#include "board/pins.h"
#include "config.h"
#include "data_types.h"
#include "pattern/key_seq.h"
#include "util/hid_times.h"

namespace typing_latency_tester::adc::raw_capture {

namespace {

/// Reads per burst: 100 ms at 500 kS/s, 100 KB.
///
/// Sized to one read when the capture isn't built, so releases carry no
/// buffer.
constexpr size_t kBurstReads = kAdcRawCapture ? 50'000 : 1;
/// Raw reads, bit 15 set where the ADC flagged a conversion error.
constinit std::array<uint16_t, kBurstReads> burst{};

/// Settling time after typing, before an A or B burst.
constexpr impl::SpanMs kSettle{300};
/// Lead of the transition burst's start before typing B.
constexpr impl::SpanMs kTransitionLead{10};
/// Pause before and after the whole capture, as `Baseline` uses.
constexpr impl::SpanMs kDelayToSee{400};
/// Wait past the 100 ms burst before giving up on the stream.
constexpr impl::SpanUs kBurstTimeout{500'000};
/// Pause between pumps of a burst, a subsample's worth of reads.
///
/// Each pump then copies about 25 rather than polling the ring at a few MHz,
/// while the 16 ms ring stays all margin.
constexpr impl::SpanUs kPumpPause{50};

/// Pauses between pumps by spinning on the clock.
///
/// Not by `sleep_us`, whose alarm path is a suspect in a 16 ms stall of the
/// pump seen once on a Tiny 2040.
void PausePump(Board& board) {
  const auto until = board.micros() + kPumpPause;
  while (board.micros() < until) {
  }
}

/// How a burst ended.
struct BurstEnd {
  /// The stream's FIFO overflowed: reads were lost and indices shifted.
  bool over;
  /// The ring overwrote reads before they were copied.
  ///
  /// The CPU was away longer than the ring covers.
  bool lapped;
  /// The stream stopped delivering; the reads are partial.
  bool timeout;
  /// The most reads one pump found waiting, the longest the pump was away.
  size_t max_gap_reads;
  /// The read of the burst at which that pump happened.
  size_t max_gap_at;
};

/// A burst copied out of the stream's ring as its reads land.
///
/// The stream runs regardless; a burst is just a span of its indices,
/// pumped into `burst` while the CPU is free so the ring never laps it.
class Burst {
 public:
  /// Begins with the next read to land.
  Burst() : first_(stream::Newest() + 1) {}

  /// Index of the burst's first read.
  [[nodiscard]] stream::Index first() const { return first_; }

  /// Copies what landed since the last pump.
  ///
  /// Returns true once the burst is whole, or lapped, since the rest is gone.
  bool Pump() {
    const auto copied =
        stream::Copy(first_ + copied_, std::span{burst}.subspan(copied_));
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

  /// Pumps for `duration`, in place of a plain delay.
  void PumpFor(Board& board, impl::SpanMs duration) {
    const auto start_us = board.micros();
    while (board.micros() - start_us < duration) {
      Pump();
      PausePump(board);
    }
  }

  /// Pumps until the burst is whole or the timeout, and reports how it ended.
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
    return {.over = stream::Overflowed(),
            .lapped = lapped_,
            .timeout = timeout,
            .max_gap_reads = max_gap_reads_,
            .max_gap_at = max_gap_at_};
  }

 private:
  stream::Index first_;
  size_t copied_{0};
  bool lapped_{false};
  size_t max_gap_reads_{0};
  size_t max_gap_at_{0};
};

/// Types keys, returning the first key's times, as `Sampler` does.
[[nodiscard]] HidTimes TypeTimed(Board& board, const KeySeq& keys) {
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

/// Prints the burst buffer as one hex string, four lowercase digits per read.
void PrintReadsHex(TltPrint& cdc) {
  constexpr std::string_view kHexDigits("0123456789abcdef");
  // Chunks bound the stack use
  constexpr size_t kChunkReads = 64;
  std::array<char, kChunkReads * 4> chunk;

  for (size_t i = 0; i < burst.size(); i += kChunkReads) {
    size_t n = 0;
    // Format chunk's reads as hex
    for (size_t j = i; j < burst.size() && j < i + kChunkReads; ++j) {
      const uint16_t read = burst[j];
      chunk[n++] = kHexDigits[(read >> 12) & 0xf];
      chunk[n++] = kHexDigits[(read >> 8) & 0xf];
      chunk[n++] = kHexDigits[(read >> 4) & 0xf];
      chunk[n++] = kHexDigits[read & 0xf];
    }
    cdc.print(std::string_view{chunk.data(), n});
  }
}

/// What one burst saw, beyond the reads in `burst`.
struct BurstInfo {
  /// The kind of burst: `a`, `b`, or `ab`.
  ///
  /// A `const char*`, as `Log`'s `%s` needs the terminator.
  const char* kind;
  stream::Index first;
  BurstEnd end;
  /// Transition burst only: micros() before typing B, and B's first key.
  bool has_press;
  impl::Microseconds type_pre_us;
  HidTimes press;
};

/// Sends one `adc_raw` document: metadata, then the reads.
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
    cdc.print(R"(, "hid_press_que_us":)");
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
constexpr impl::SpanUs kDrainTimeout{1'000'000};

/// Waits for the CDC buffer to empty, pumping TinyUSB as `Type` does.
///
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
  Log.noticeln("ADC capture: CDC drained in %u μs",
               static_cast<uint32_t>((board.micros() - start_us).count()));
}

/// Logs the stream's time base against the clock.
///
/// Logs the newest read's time by index arithmetic minus `micros()` now,
/// which should sit within a few μs of zero for as long as the stream runs.
/// Drift here means the pairing or the shared-crystal assumption is wrong.
void LogTimeBase(Board& board) {
  const stream::Index newest = stream::Newest();
  // Usually negative: the newest read landed just before now.
  // The unsigned difference wraps, and the cast brings the sign back.
  const impl::OffsetUs skew{
      static_cast<int32_t>((stream::TimeOf(newest) - board.micros()).count())};
  Log.noticeln("ADC stream: index %u, laps %u, index time minus micros %d μs",
               static_cast<uint32_t>(newest), stream::Laps(), skew.count());
}

/// Logs a burst's end to the debug UART, sends it to the host, and drains.
void LogAndSend(Board& board, TltPrint& cdc, const Pattern& pattern,
                const BurstInfo& info) {
  Log.noticeln("ADC capture: burst %s done, over %T lapped %T timeout %T",
               info.kind, info.end.over, info.end.lapped, info.end.timeout);
  // The pump's longest absence, in the stream's 2 μs reads
  Log.noticeln("ADC capture: longest pump gap %u μs, at %u ms into the burst",
               static_cast<uint32_t>(info.end.max_gap_reads *
                                     stream::kReadPeriod.count()),
               static_cast<uint32_t>(info.end.max_gap_at *
                                     stream::kReadPeriod.count() / 1000));
  LogTimeBase(board);
  SendBurst(cdc, pattern, info);
  Log.noticeln("ADC capture: burst %s sent", info.kind);
  DrainCdc(board, cdc);
}

/// Reads a burst on a settled screen, then sends it.
void SteadyBurst(Board& board, TltPrint& cdc, const Pattern& pattern,
                 const char* kind) {
  board.delay(kSettle);
  Log.noticeln("ADC capture: burst %s start", kind);
  Burst reads;
  BurstInfo info{.kind = kind,
                 .first = reads.first(),
                 .end = {},
                 .has_press = false,
                 .type_pre_us = {},
                 .press = {}};
  info.end = reads.Finish(board);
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
  // (clear->s,  s->a,  a->b b->a)
  board.Type(pattern.clear_and_at_sensor);
  board.delay(kDelayToSee);
  board.Type(pattern.a_from_sensor);
  board.Type(pattern.b_from_a);
  board.Type(pattern.a_from_b);

  // Steady A, then steady B    (a->b)
  SteadyBurst(board, cdc, pattern, "a");
  board.Type(pattern.b_from_a);
  SteadyBurst(board, cdc, pattern, "b");

  // Back to A, settle     (b->a)
  board.Type(pattern.a_from_b);
  board.delay(kSettle);

  // Start the burst just before typing B, so the
  // transition lands inside it. The ring covers the typing's ack waits,
  // pumped either side of them; `lapped` says if it didn't.
  Log.noticeln("ADC capture: burst ab start");
  Burst reads;
  BurstInfo info{.kind = "ab",
                 .first = reads.first(),
                 .end = {},
                 .has_press = true,
                 .type_pre_us = {},
                 .press = {}};
  reads.PumpFor(board, kTransitionLead);

  // Transition   (a->b)
  info.type_pre_us = board.micros();
  info.press = TypeTimed(board, pattern.b_from_a);
  info.end = reads.Finish(board);
  LogAndSend(board, cdc, pattern, info);

  // Return to sensor position  (b->a,  a->s)
  board.Type(pattern.a_from_b);
  board.Type(pattern.sensor_from_a);
  board.delay(kDelayToSee);
  Log.noticeln("ADC capture: end");
}

}  // namespace typing_latency_tester::adc::raw_capture
