// Send document messages to host over USB CDC serial port in JSON.
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#ifndef TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_MESSAGE_H_
#define TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_MESSAGE_H_

#include <optional>
#include <string_view>

#include "baseline.h"
#include "data_types.h"
#include "pal/board.h"
#include "pal/print.h"
#include "report/final.h"
#include "sample/sample_array.h"

namespace typing_latency_tester {

/// Sends 'pre_start' to host, with `device_test_start_ms` as a test ID.
void SendPreStartMsg(Board& board, TltPrint& cdc,
                     impl::Milliseconds test_start);

/// Sends 'start' to host.
///
/// Sends: pattern, the baseline's A and B means, ranges, and B goal,
/// tester board, firmware version, selected Hz, starting period.
void SendStartMsg(Board& board, TltPrint& cdc,
                  impl::MicrosecondsF selected_period,
                  impl::MicrosecondsF start_period, const Pattern& pattern,
                  const Baseline& baseline);

/// Sends 'ab' to host, with bright, MAD, time, and latency.
///
/// `press_delay_end` is when the refresh delay returned, from device boot;
/// the gap to the press queue is the tester's own lag.
/// `samp` is timed from the press queue, so its crossing, when there is
/// one, goes out as `cross_from_press_us`.
void SendAbMsg(Board& board, TltPrint& cdc, size_t id, size_t sub_interval,
               size_t pass, impl::Microseconds press_delay_end,
               const HidTimes& hid_times, const SampleArrayLarge& samp);

/// Sends 'end' to host, with latencies, bins counts, and histogram.
///
/// A `range` or `histogram` with no text goes out as null,
/// as with no latencies.
void SendEndMsg(Board& board, TltPrint& serial_cdc, const Sampler& sampler,
                std::optional<std::string_view> range,
                const std::array<unsigned, report::kHistLen>& hist_counts,
                std::optional<std::string_view> histogram);

/// Sends 'post_end' to host.
///
/// The message is mostly empty.
void SendPostEndMsg(Board& board, TltPrint& cdc);

}  // namespace typing_latency_tester
#endif  // TLT_FIRMWARE_LIB_TLT_COMMON_SRC_REPORT_MESSAGE_H_
