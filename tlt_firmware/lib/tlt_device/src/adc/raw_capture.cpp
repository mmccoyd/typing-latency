// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "adc/raw_capture.h"

#include <Adafruit_TinyUSB.h>
#include <Arduino.h>
#include <ArduinoLog.h>
#include <hardware/adc.h>
#include <hardware/dma.h>
#include <hardware/sync.h>

#include <array>
#include <cstdint>

#include "config.h"
#include "data_types.h"
#include "util/hid_times.h"

namespace typing_latency_tester::adc::raw_capture {

namespace {

// The sensor's ADC channel, from its GPIO, by the core's own layout.
// The SDK's ADC_BASE_PIN can't be used here: Arduino.h includes it before
// the variant sets PICO_RP2350A, so it reads 40 on an RP2350A board.
// The core's __FIRSTANALOGGPIO comes after, as analogRead() uses.
static_assert(kSensorPin >= __FIRSTANALOGGPIO && kSensorPin < __GPIOCNT,
              "kSensorPin must be an external ADC input.");
constexpr uint kSensorChannel = kSensorPin - __FIRSTANALOGGPIO;

/// Reads per burst: 100 ms at 500 kS/s, 100 KB.
/// Sized to one read when the capture is off, so releases carry no buffer.
constexpr size_t kBurstReads = kAdcRawCapture ? 50'000 : 1;
/// Raw reads, bit 15 set where the ADC flagged a conversion error.
std::array<uint16_t, kBurstReads> burst;

/// Reads left at which the tail runs with interrupts off, 200 µs.
/// The FIFO holds 8 reads, 16 µs, between the DMA finishing and the ADC
/// stopping; an interrupt there would set OVER after the burst is whole.
constexpr uint32_t kTailReads = 100;

/// Settling time after typing, before an A or B burst.
constexpr impl::Milliseconds kSettle{300};
/// Lead of the transition burst's start before typing B.
constexpr impl::Milliseconds kTransitionLead{10};
/// Pause before and after the whole capture, as `Baseline` uses.
constexpr impl::Milliseconds kDelayToSee{400};

/// DMA channel, claimed once on first use.
int dma_channel = -1;

/// Start a burst into `burst`: DMA first, then the free-running ADC.
/// Returns the micros() time just before the ADC starts.
impl::Microseconds StartBurst(Board& board) {
  if (dma_channel < 0) {
    dma_channel = dma_claim_unused_channel(true);
  }

  // ADC on the sensor at full rate, every read to the FIFO with its
  // error flag, a DMA request per read.
  // A reset leaves analogRead()'s cached input stale only if the channel
  // changes, and it doesn't.
  adc_init();
  adc_gpio_init(kSensorPin);
  adc_select_input(kSensorChannel);
  adc_set_clkdiv(0.0f);
  // Clear stale flags before the setup: a plain write zeroes the rest of
  // FCS, so after it, it would turn the FIFO and its DREQ back off.
  adc_hw->fcs = ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS;  // write 1 clears
  adc_fifo_setup(true, true, 1, true, false);
  adc_fifo_drain();

  // 16-bit reads from the FIFO into the buffer, paced by the ADC
  dma_channel_config config = dma_channel_get_default_config(dma_channel);
  channel_config_set_transfer_data_size(&config, DMA_SIZE_16);
  channel_config_set_read_increment(&config, false);
  channel_config_set_write_increment(&config, true);
  channel_config_set_dreq(&config, DREQ_ADC);
  dma_channel_configure(dma_channel, &config, burst.data(), &adc_hw->fifo,
                        burst.size(), true);

  // Read i lands 2 µs × (i + 1) after the ADC starts
  const auto start_us = board.micros();
  adc_run(true);
  return start_us;
}

/// Wait past the 100 ms burst before giving up on the DMA.
constexpr impl::Microseconds kBurstTimeout{500'000};

/// How a burst ended.
struct BurstEnd {
  /// The FIFO overflowed: the DMA fell behind within the burst.
  bool over;
  /// The DMA didn't finish in time; the reads are partial.
  bool timeout;
};

/// Wait for the burst to fill, stop the ADC, and report how it ended.
BurstEnd FinishBurst(Board& board, impl::Microseconds start_us) {
  // Most of the burst runs with interrupts on, so typing still works.
  // A timeout reports the DMA and ADC state rather than hanging silently.
  bool timeout = false;
  while (dma_channel_hw_addr(dma_channel)->transfer_count > kTailReads) {
    if (board.micros() - start_us > kBurstTimeout) {
      Log.errorln("ADC capture: DMA timeout, %u left, ADC CS 0x%x FCS 0x%x",
                  dma_channel_hw_addr(dma_channel)->transfer_count,
                  adc_hw->cs, adc_hw->fcs);
      dma_channel_abort(dma_channel);
      timeout = true;
      break;
    }
  }

  // The tail and the stop run with interrupts off, so OVER means the
  // DMA fell behind within the burst, not that the stop came late.
  const uint32_t irq_state = save_and_disable_interrupts();
  if (!timeout) {
    dma_channel_wait_for_finish_blocking(dma_channel);
  }
  adc_run(false);
  restore_interrupts(irq_state);

  // Read OVER, then leave the ADC idle with the FIFO off, per adc.md
  while (!(adc_hw->cs & ADC_CS_READY_BITS)) {
  }
  const bool over = (adc_hw->fcs & ADC_FCS_OVER_BITS) != 0;
  adc_fifo_drain();
  adc_fifo_setup(false, false, 0, false, false);
  adc_hw->fcs = ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS;
  return {over, timeout};
}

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
  impl::Microseconds start_us;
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
  cdc.print(R"(", "clkdiv": 0, "read_us": 2, "start_us": )");
  cdc.printU64(info.start_us.count());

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

/// Log a burst's end to the debug UART, send it to the host, and drain.
void LogAndSend(Board& board, TltPrint& cdc, const Pattern& pattern,
                const BurstInfo& info) {
  Log.noticeln("ADC capture: burst %s done, over %T timeout %T; sending",
               info.kind, info.end.over, info.end.timeout);
  SendBurst(cdc, pattern, info);
  Log.noticeln("ADC capture: burst %s sent", info.kind);
  DrainCdc(board, cdc);
}

/// Burst on a settled screen, then send it.
void SteadyBurst(Board& board, TltPrint& cdc, const Pattern& pattern,
                 const char* kind) {
  board.delay(kSettle);
  Log.noticeln("ADC capture: burst %s start", kind);
  BurstInfo info{kind, StartBurst(board), {}, false, {}, {}};
  info.end = FinishBurst(board, info.start_us);
  LogAndSend(board, cdc, pattern, info);
}

}  // namespace

void Run(Board& board, TltPrint& cdc, const Pattern& pattern) {
  Log.noticeln("ADC capture: start, pattern %s", pattern.name);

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

  // Back to A, settle, and start the burst just before typing B,
  // so the transition lands inside it
  board.Type(pattern.a_from_b);
  board.delay(kSettle);
  Log.noticeln("ADC capture: burst ab start");
  BurstInfo info{"ab", StartBurst(board), {}, true, {}, {}};
  board.delay(kTransitionLead);
  info.type_pre_us = board.micros();
  info.press = TypeTimed(board, pattern.b_from_a);
  info.end = FinishBurst(board, info.start_us);
  LogAndSend(board, cdc, pattern, info);

  // Return to center
  board.Type(pattern.a_from_b);
  board.Type(pattern.sensor_from_a);
  board.delay(kDelayToSee);
  Log.noticeln("ADC capture: end");
}

}  // namespace typing_latency_tester::adc::raw_capture
