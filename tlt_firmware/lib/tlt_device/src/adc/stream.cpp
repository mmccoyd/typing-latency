// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "adc/stream.h"

#include <Arduino.h>
#include <hardware/adc.h>
#include <hardware/dma.h>
#include <hardware/irq.h>
#include <hardware/sync.h>
#include <pico/time.h>

#include <cstring>

#include "board/pins.h"
#include "system/error_out.h"

// How the stream is wired
//
// The ADC free-runs on the sensor at DIV = 0, a conversion every 2 μs.
// Each conversion lands in its FIFO as a 16-bit read, the ERR
// flag in bit 15, and the FIFO raises a DMA request for each one.
//
// Two DMA channels keep the sensor reads flowing with no gap:
//
// -   The ring channel moves each read from the FIFO into `ring`,
//     16-bit, write address wrapping on the ring's power-of-two size.
//     Its transfer count is one lap, so it completes once a lap.
// -   The restart channel is chained from it: on the ring channel's
//     completion it writes `lap_count` into the ring channel's transfer
//     count trigger alias, which starts the next lap. Its addresses never
//     move, so it needs no reset between laps. The FIFO's eight reads,
//     16 μs, cover the hand-off.
//
// The ring channel's completion interrupt counts `laps`, and the absolute
// index of a read is laps × ring size plus its slot. The write address
// gives the slot of the next read, and a lap that has completed in
// hardware but not yet interrupted shows as the channel's pending flag,
// so `NewestLocked` folds that in.
//
// Time comes from one pairing at start: with interrupts off, catch a read
// as it lands and take `time_us_64()`. The ADC clock and the timer run
// off the same crystal, so index × 2 μs from that pairing is each read's
// time until a read is lost. A FIFO overflow loses reads and sets the
// sticky OVER, which `Overflowed` exposes and `Repair` re-pairs after.
//
// Consumers read behind the write address through `Copy`, which checks
// after copying that the ring hadn't come round onto the span.

namespace typing_latency_tester::adc::stream {

namespace {

// The sensor's ADC channel, from its GPIO, by the core's own layout.
// The SDK's ADC_BASE_PIN can't be used here: Arduino.h includes it before
// the variant sets PICO_RP2350A, so it reads 40 on an RP2350A board.
// The core's __FIRSTANALOGGPIO comes after, as analogRead() uses.
static_assert(kSensorPin >= __FIRSTANALOGGPIO && kSensorPin < __GPIOCNT,
              "kSensorPin must be an external ADC input.");
constexpr uint kSensorChannel = kSensorPin - __FIRSTANALOGGPIO;

/// The ring's size in bytes, a power of two.
///
/// The DMA's address wrap needs a power of two,
/// and the buffer aligned to that size.
constexpr size_t kRingBytes = kRingReads * sizeof(uint16_t);
static_assert((kRingBytes & (kRingBytes - 1)) == 0,
              "The ring must be a power of two bytes for the DMA wrap.");
constexpr uint kRingBits = __builtin_ctz(kRingBytes);

/// The ring. Raw reads, bit 15 set where the ADC flagged a conversion error.
alignas(kRingBytes) constinit uint16_t ring[kRingReads];

/// The DMA interrupt line used; TinyUSB and the core leave it alone.
constexpr uint kDmaIrqIndex = 1;

/// Channel writing the ring, one lap per transfer.
///
/// `NUM_DMA_CHANNELS`, one past the last channel, until `Start` claims one.
constinit uint ring_channel = NUM_DMA_CHANNELS;
/// Channel chained from the ring channel that starts its next lap.
///
/// Starts it by writing the transfer count's trigger alias
/// from `kRingReads` in memory.
/// Unclaimed until `Start`, as `ring_channel`.
constinit uint restart_channel = NUM_DMA_CHANNELS;
/// What the restart channel writes: a lap's worth of reads.
///
/// In RAM, not const in flash, so the restart never waits on XIP.
constinit uint32_t lap_count = kRingReads;

/// Laps the ring channel has completed, counted in its interrupt.
///
/// Its only writer is the `OnLap` interrupt.
constinit volatile uint32_t laps = 0;

/// The pairing: the read at `pair_index` landed at `pair_time`.
constinit Index pair_index = 0;
constinit impl::Microseconds pair_time{0};

constinit bool started = false;

/// Increments the DMA lap counter, as the DMA interrupt's handler.
///
/// Kept in RAM so an XIP cache miss doesn't delay it.
void __not_in_flash_func(OnLap)() {
  if (dma_irqn_get_channel_status(kDmaIrqIndex, ring_channel)) {
    dma_irqn_acknowledge_channel(kDmaIrqIndex, ring_channel);
    laps = laps + 1;  // volatile: this is its only writer
  }
}

/// `Newest` with interrupts already off.
///
/// The index is laps × ring plus the write address's offset, and the two
/// race: a lap completes in hardware before its interrupt runs.
/// The pending flag says it did; it's read either side of the address
/// so the pair is consistent, and interrupts being off keeps `laps`
/// still.
Index NewestLocked() {
  const uint32_t lap = laps;
  bool pending = dma_irqn_get_channel_status(kDmaIrqIndex, ring_channel);
  uintptr_t write_addr;
  bool pending_after;
  do {
    write_addr = dma_channel_hw_addr(ring_channel)->write_addr;
    pending_after = dma_irqn_get_channel_status(kDmaIrqIndex, ring_channel);
    if (pending_after == pending) {
      break;
    }
    pending = pending_after;
  } while (true);

  // The write address is the next slot; the read before it is the newest
  const size_t next =
      (write_addr - reinterpret_cast<uintptr_t>(ring)) / sizeof(uint16_t);
  const auto lap_total = static_cast<Index>(lap + (pending ? 1 : 0));
  return lap_total * kRingReads + next - 1;
}

/// How many times `Pair` checks for a read before calling the stream dead.
///
/// A read lands every 2 μs, and this many checks take well under a second.
/// A count, not a clock read, so the check adds a cycle or two to the
/// catch rather than a call.
constexpr uint32_t kPairChecks = 1'000'000;

/// Pairs the newest index with the time, by catching a read as it lands.
///
/// Interrupts off so nothing lands between the catch and the clock read.
/// A stream that delivers no read is a fatal error:
/// every sample is reduced from it, and nothing here can restart it.
void Pair() {
  const uint32_t irq_state = save_and_disable_interrupts();
  const uintptr_t before = dma_channel_hw_addr(ring_channel)->write_addr;
  uint32_t checks_left = kPairChecks;
  while (dma_channel_hw_addr(ring_channel)->write_addr == before) {
    checks_left--;
    if (checks_left == 0) {
      // Interrupts back on first, as the error's serial outputs need them
      restore_interrupts(irq_state);
      ErrorFatal("ADC stream delivered no read to pair with the clock.");
    }
  }
  const impl::Microseconds now{time_us_64()};
  const Index newest = NewestLocked();
  restore_interrupts(irq_state);
  pair_index = newest;
  pair_time = now;
}

}  // namespace

void Start() {
  if (started) {
    return;
  }
  started = true;
  // With `true` a claim panics if no channel is free, so it's never negative
  ring_channel = static_cast<uint>(dma_claim_unused_channel(true));
  restart_channel = static_cast<uint>(dma_claim_unused_channel(true));

  // ADC on the sensor at full rate, every read to the FIFO with its error
  // flag, a DMA request per read.
  adc_init();
  adc_gpio_init(kSensorPin);
  adc_select_input(kSensorChannel);
  adc_set_clkdiv(0.0f);
  // Clear stale flags before the setup: a plain write zeroes the rest of
  // FCS, so after it, it would turn the FIFO and its DREQ back off.
  adc_hw->fcs = ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS;  // write 1 clears
  adc_fifo_setup(true, true, 1, true, false);
  adc_fifo_drain();

  // The restart channel: one word, `lap_count`, into the ring channel's
  // transfer count trigger alias. Neither address moves, so it needs no
  // reset between laps; the ring channel's chain triggers it.
  dma_channel_config restart = dma_channel_get_default_config(restart_channel);
  channel_config_set_transfer_data_size(&restart, DMA_SIZE_32);
  channel_config_set_read_increment(&restart, false);
  channel_config_set_write_increment(&restart, false);
  dma_channel_configure(restart_channel, &restart,
                        &dma_hw->ch[ring_channel].al1_transfer_count_trig,
                        &lap_count, 1, false);

  // The ring channel: 16-bit reads from the FIFO, paced by the ADC, the
  // write address wrapping on the ring. Its count is one lap, so it
  // completes once a lap: the chain restarts it within the FIFO's 16 μs,
  // and the completion interrupt counts the lap.
  dma_channel_config config = dma_channel_get_default_config(ring_channel);
  channel_config_set_transfer_data_size(&config, DMA_SIZE_16);
  channel_config_set_read_increment(&config, false);
  channel_config_set_write_increment(&config, true);
  channel_config_set_ring(&config, true, kRingBits);
  channel_config_set_dreq(&config, DREQ_ADC);
  channel_config_set_chain_to(&config, restart_channel);
  dma_channel_configure(ring_channel, &config, ring, &adc_hw->fifo, kRingReads,
                        false);

  // The lap interrupt, shared and at the lowest priority: once in 16 ms,
  // and it must never delay the HID ack stamp.
  dma_irqn_set_channel_enabled(kDmaIrqIndex, ring_channel, true);
  irq_add_shared_handler(DMA_IRQ_0 + kDmaIrqIndex, OnLap,
                         PICO_SHARED_IRQ_HANDLER_LOWEST_ORDER_PRIORITY);
  irq_set_priority(DMA_IRQ_0 + kDmaIrqIndex, PICO_LOWEST_IRQ_PRIORITY);
  irq_set_enabled(DMA_IRQ_0 + kDmaIrqIndex, true);

  // DMA first, then the ADC, per the datasheet's start order
  dma_channel_start(ring_channel);
  adc_run(true);
  Pair();
}

bool Started() { return started; }

Index Newest() {
  const uint32_t irq_state = save_and_disable_interrupts();
  const Index newest = NewestLocked();
  restore_interrupts(irq_state);
  return newest;
}

uint16_t Latest() {
  // Its slot can't be overwritten within the ring's 16 ms of getting here
  return ring[Newest() % kRingReads];
}

// Microseconds is unsigned, so the arithmetic below branches on which
// side of the pairing it's on and subtracts the smaller from the larger.

impl::Microseconds TimeOf(Index index) {
  if (index >= pair_index) {
    return pair_time + kReadPeriod * (index - pair_index);
  }
  return pair_time - kReadPeriod * (pair_index - index);
}

Index IndexAt(impl::Microseconds at) {
  // The nearest read: offset rounded to whole periods
  const impl::Microseconds half = kReadPeriod / 2;
  if (at >= pair_time) {
    return pair_index + (at - pair_time + half) / kReadPeriod;
  }
  // Clamped at the first read: a time before the stream began would
  // otherwise wrap the unsigned index
  const Index back = (pair_time - at + half) / kReadPeriod;
  return back < pair_index ? pair_index - back : 0;
}

std::expected<size_t, Lapped> Copy(Index first, std::span<uint16_t> out) {
  // As many as have landed, up to what `out` holds
  const Index newest = Newest();
  if (newest < first || out.empty()) {
    return 0;
  }
  const Index landed = newest - first + 1;
  const size_t count =
      landed < out.size() ? static_cast<size_t>(landed) : out.size();

  // Up to two runs, split where the ring wraps
  const size_t start = first % kRingReads;
  const size_t to_end = kRingReads - start;
  if (count <= to_end) {
    std::memcpy(out.data(), &ring[start], count * sizeof(uint16_t));
  } else {
    std::memcpy(out.data(), &ring[start], to_end * sizeof(uint16_t));
    std::memcpy(out.subspan(to_end).data(), &ring[0],
                (count - to_end) * sizeof(uint16_t));
  }

  // Valid only if the oldest copied slot was still `first` when done:
  // the DMA kept writing through the copy.
  // Nothing's overwritten in the first lap, which the subtraction would
  // otherwise wrap on.
  const Index written = Newest() + 1;
  if (written > kRingReads && first < written - kRingReads) {
    return std::unexpected(Lapped{});
  }
  return count;
}

bool Overflowed() { return (adc_hw->fcs & ADC_FCS_OVER_BITS) != 0; }

void Repair() {
  // Clear OVER through the set alias, which writes 1 to it and the
  // current values back to the rest of FCS; a plain write would turn the
  // FIFO and its DREQ off.
  hw_set_bits(&adc_hw->fcs, ADC_FCS_OVER_BITS);
  Pair();
}

void StopForFatalTest() {
  // With no conversions no read lands, so the pairing runs out of checks
  adc_run(false);
  Pair();
}

uint32_t Laps() { return laps; }

}  // namespace typing_latency_tester::adc::stream
