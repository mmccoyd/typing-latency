// The always-on ADC stream: the sensor read by DMA into a ring, from boot.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// How it's wired is at the top of `stream.cpp`.

#ifndef TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_ADC_STREAM_H_
#define TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_ADC_STREAM_H_

#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>

#include "data_types.h"

// Using the stream
//
// `Start()` once, at setup, after the last `analogRead`: from then on
// the stream owns the ADC, and the sensor's reads land in a ring, one
// every 2 μs, whether or not anyone is reading.
//
// A read is named by its `Index`, which counts from the stream's start
// and never wraps. Indices and time convert both ways, `TimeOf` and
// `IndexAt`, by arithmetic from one pairing taken at start, so a
// `micros()` stamp such as a key press names a read directly.
//
// A consumer is a cursor and a loop: pick a start index, `Newest() + 1`
// for "from now", then call `Copy` with the cursor and the most reads it
// wants, advance the cursor by the count returned, and repeat. The ring
// holds 16 ms, so a consumer that pumps more often than that never
// loses a read; one that was away longer gets `Lapped` instead of
// silently wrong data. `Latest()` is the one-read shortcut.
//
// `Overflowed()` says the FIFO dropped reads, which shifts every later
// index against time; check it per window and `Repair()` to re-pair.
// `ERR` reads stay in the ring with bit 15 set, for the consumer to mask
// or drop.

namespace typing_latency_tester::adc::stream {

/// A read's position in the stream, counted from the stream's start.
///
/// 64-bit, so it never wraps: 2^32 reads is only 2.4 hours.
using Index = uint64_t;

/// Time between reads: one conversion at the full rate, `DIV = 0`.
constexpr impl::SpanUs kReadPeriod{2};

/// Reads the ring holds, 16 ms.
///
/// Sized to the longest the CPU is away while a consumer is reading,
/// mostly a key's HID ack waits, with margin.
constexpr size_t kRingReads = 8'192;

/// Starts the stream, once; later calls do nothing.
///
/// The ADC free-runs on the sensor at 500 kS/s with its FIFO feeding a
/// DMA ring of `kRingReads` 16-bit reads, `ERR` in bit 15.
/// From here on this owns the ADC: nothing else may call `adc_init` or
/// `analogRead`, since either reconfigures it.
/// Ends with the pairing of an index to `micros()` that `TimeOf` and
/// `IndexAt` compute from.
void Start();

/// Whether `Start` has run.
[[nodiscard]] bool Started();

/// Index of the newest read the DMA has finished writing.
[[nodiscard]] Index Newest();

/// The newest read itself, raw: 12 bits, `ERR` in bit 15.
[[nodiscard]] uint16_t Latest();

/// Returns the time the read at `index` landed.
///
/// Computed by arithmetic from the pairing.
/// Exact to the pairing's error, under a microsecond, for as long as no
/// read is lost; see `Overflowed`.
[[nodiscard]] impl::Microseconds TimeOf(Index index);

/// Returns the index of the read nearest to time `at`.
///
/// Computed by the same arithmetic as `TimeOf`.
/// Returns the first read, index 0, for a time before the stream began.
[[nodiscard]] Index IndexAt(impl::Microseconds at);

/// The ring overwrote reads before they were copied.
///
/// The consumer fell a ring behind,
/// so the CPU was away longer than the ring covers.
struct Lapped {};

/// Copies reads from `first` on into `out`, up to its size.
///
/// Copies as many as have landed, so a consumer is a cursor advanced by the
/// count returned, with no arithmetic against `Newest`.
///
/// Lapped, with `out` not to be trusted, if the ring overwrote any of
/// them before the copy finished.
[[nodiscard]] std::expected<size_t, Lapped> Copy(Index first,
                                                 std::span<uint16_t> out);

/// Whether the FIFO has overflowed since the last `Repair`.
///
/// A lost read shifts every later index against time, so the mapping
/// isn't to be trusted until the pairing is redone.
/// A flagged read, `ERR`, still fills its slot and doesn't shift anything.
[[nodiscard]] bool Overflowed();

/// Clears the overflow and redoes the pairing.
void Repair();

/// Stops the ADC and pairs again, which ends in the fatal error.
///
/// A development tool, to show a dead stream's fatal error on hardware.
void StopForFatalTest();

/// Laps the ring has completed, for diagnostics.
[[nodiscard]] uint32_t Laps();

}  // namespace typing_latency_tester::adc::stream

#endif  // TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_ADC_STREAM_H_
