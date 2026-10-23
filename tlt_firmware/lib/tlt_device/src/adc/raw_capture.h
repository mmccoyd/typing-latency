// Raw ADC capture bursts, fed by DMA, sent to the host. A dev tool.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_ADC_RAW_CAPTURE_H_
#define TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_ADC_RAW_CAPTURE_H_

#include "pal/board.h"
#include "pal/print.h"
#include "pattern/pattern.h"

namespace typing_latency_tester::adc::raw_capture {

/// Capture A, B, and AB transition bursts of the pattern, at full rate.
///
/// Each burst is 100 ms of raw 12-bit reads, 2 µs apart,
/// sent to `cdc` as one `adc_raw` JSON document after it completes:
/// the reads as one hex string, four digits per read,
/// bit 15 set where the ADC flagged a conversion error.
/// For looking at the sensor's raw signal, its noise and any backlight
/// PWM, and as the stream's test harness: a burst is the stream's reads,
/// copied out of its ring as they land.
/// After each steady burst, `ReduceMs` is timed on the ring's last ms and
/// the spread logged to the UART, the reduction's only caller for now.
/// Built by `kAdcRawCapture` in `config.h` and run by its own button,
/// `kButtonAdcCapturePin`, so a build does this and latency tests both;
/// read the CDC port with a plain serial reader, not the host utility.
void Run(Board& board, TltPrint& cdc, const Pattern& pattern);

}  // namespace typing_latency_tester::adc::raw_capture

#endif  // TLT_FIRMWARE_LIB_TLT_DEVICE_SRC_ADC_RAW_CAPTURE_H_
