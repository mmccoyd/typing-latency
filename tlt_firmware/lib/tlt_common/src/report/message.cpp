// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "report/message.h"

#include <optional>
#include <string_view>

#include "config.h"
#include "pal/board.h"
#include "refresh/model.h"
#include "report/sample_print.h"
#include "sample/latency.h"
#include "sample/ms_window.h"

namespace typing_latency_tester {

namespace {
// Serial's available writable bytes, to know when buffer is as
// flushed as when we got it.
// Set in SendHeader(), used in SendFooter().
constinit int32_t available_for_write_start{0};

/// Sends message opening '{' and type field.
///
/// The fake computer relies on this one-field-per-line, type first format.
void SendHeader(TltPrint& cdc, std::string_view type) {
  available_for_write_start = cdc.availableForWrite();
  // type
  cdc.println("{");
  cdc.print(R"(    "type": ")");
  cdc.print(type);
  cdc.println(R"(",)");
  cdc.print(R"(    "data_format_version": ")");
  cdc.print(kDataFormatVersion);
  cdc.println(R"(",)");
}

/// Sends message timestamp field and closing '}'.
///
/// Timestamp is the last field as host parses full JSON before giving it
/// to the application core. So timestamp last makes its difference from
/// host time more predictable.
///
/// The fake computer relies on this one-field-per-line format.
void SendFooter(Board& board, TltPrint& cdc) {
  cdc.print(R"(    "device_message_us": )");
  cdc.printU64(board.micros().count());
  cdc.println();
  cdc.println("}");

  // Allow message to finish and give TinyUSB a chance to catch up.
  // Running just TinyUSBDevice.task() isn't enough.
  cdc.flush();
  while (cdc.availableForWrite() < available_for_write_start) {
    // Wait, letting the arduino-pico core run its task() to update the state
    board.delay(impl::SpanMs{1});
  }
}

/// The wire spelling of a period source, as the end schema's enum lists them.
std::string_view PeriodSourceName(PeriodSource source) {
  switch (source) {
    using enum PeriodSource;
    case kSelected:
      return "selected";
    case kEarlierFit:
      return "earlier_fit";
    case kFit:
      return "fit";
  }
  return "unknown";  // unreachable with a valid enum; keeps the JSON a string
}

/// Prints `"<key>": "<text>",` on its own line, or null for no text.
void PrintStringOrNull(TltPrint& cdc, std::string_view key,
                       std::optional<std::string_view> text) {
  cdc.print(R"(    ")");
  cdc.print(key);
  cdc.print(R"(": )");
  if (text) {
    cdc.print("\"");
    cdc.print(*text);
    cdc.println(R"(",)");
  } else {
    cdc.println("null,");
  }
}

/// Returns the end's `latency_fail_reason`.
///
/// It's the reason the transitions with no latency share,
/// `multiple` when theirs differ,
/// or nothing when every transition has a latency.
std::optional<std::string_view> EndLatencyFailName(
    const Sampler::LatencyFails& fails) {
  std::optional<LatencyFail> shared;
  for (const auto& fail : fails) {
    if (!fail) {
      continue;
    }
    if (shared && *shared != *fail) {
      return "multiple";
    }
    shared = fail;
  }
  if (!shared) {
    return std::nullopt;
  }
  return WireName(*shared);
}
}  // namespace

void SendPreStartMsg(Board& board, TltPrint& cdc,
                     impl::Milliseconds test_start) {
  SendHeader(cdc, "pre_start");

  cdc.print(R"(    "device_test_start_ms": )");
  cdc.printU64(test_start.count());
  cdc.println(",");

  SendFooter(board, cdc);
}

void SendStartMsg(Board& board, TltPrint& cdc,
                  impl::MicrosecondsF selected_period,
                  impl::MicrosecondsF start_period, const Pattern& pattern,
                  const Baseline& baseline) {
  SendHeader(cdc, "start");

  cdc.print(R"(    "pattern": ")");
  cdc.print(pattern.name);
  cdc.println(R"(",)");

  PrintBright(cdc, baseline.base_a(), "bright_a_base_mean");
  cdc.println(",");

  baseline.SerialPrintA(cdc);

  PrintBright(cdc, baseline.base_b(), "bright_b_base_mean");
  cdc.println(",");

  baseline.SerialPrintB(cdc);

  // The goal in whole codes, the wire's unit, as the ranges above are,
  // or null with no gap to place it in
  const auto b_goal = baseline.BGoal();
  cdc.print(R"(    "bright_b_goal": )");
  if (b_goal) {
    cdc.print(CodesFromSubSample(*b_goal).value());
  } else {
    cdc.print("null");
  }
  cdc.println(",");

  // The goal exactly as the crossing compares it, in subsample units,
  // and the two constants that give those units and their times, so the
  // host can read 'ab' subsamples as the device did
  cdc.print(R"(    "bright_b_goal_subsample": )");
  if (b_goal) {
    cdc.print(b_goal->value());
  } else {
    cdc.print("null");
  }
  cdc.println(",");

  cdc.print(R"(    "subsample_scale": )");
  cdc.print(static_cast<uint32_t>(kSubSampleScale));
  cdc.println(",");

  cdc.print(R"(    "subsamples_per_ms": )");
  cdc.print(static_cast<uint32_t>(kSubSamplesPerMs));
  cdc.println(",");

  // Tester identity, repeated per run so a capture carries its own
  // provenance. 'board_boot' has the same pair, but a host that attaches
  // after bring-up never sees it.
  cdc.print(R"(    "tester_board": ")");
  cdc.print(board.Name());
  cdc.println(R"(",)");

  cdc.print(R"(    "firmware_version": ")");
  cdc.print(kFirmwareVersion);
  cdc.println(R"(",)");

  // Hz is the user's term; the run itself works in the period.
  cdc.print(R"(    "monitor_rate_selected_hz": )");
  cdc.print(static_cast<float>(1'000'000.0 / selected_period.count()));
  cdc.println(",");

  cdc.print(R"(    "monitor_period_start_us": )");
  cdc.print(static_cast<float>(start_period.count()));
  cdc.println(",");

  // The reasons, only on a failure
  if (baseline.bright_fail()) {
    cdc.print(R"(    "bright_fail_reason": ")");
    cdc.print(WireName(*baseline.bright_fail()));
    cdc.println(R"(",)");
  }
  if (baseline.goal_fail()) {
    cdc.print(R"(    "goal_fail_reason": ")");
    cdc.print(WireName(*baseline.goal_fail()));
    cdc.println(R"(",)");
  }

  SendFooter(board, cdc);
}

void SendAbMsg(Board& board, TltPrint& cdc, size_t id, size_t sub_interval,
               size_t pass, impl::Microseconds press_delay_end,
               const HidTimes& hid_times, const SampleArrayLarge& samp) {
  SendHeader(cdc, "ab");

  cdc.print(R"(    "id": )");
  cdc.print(id);
  cdc.println(",");

  cdc.print(R"(    "subinterval": )");
  cdc.print(sub_interval);
  cdc.println(",");
  cdc.print(R"(    "pass": )");
  cdc.print(pass);
  cdc.println(",");

  // When the press was scheduled, so the host sees our own lag to the queue
  cdc.print(R"(    "press_delay_end_us": )");
  cdc.printU64(press_delay_end.count());
  cdc.println(",");

  hid_times.PrintJson(cdc, true);

  PrintSamples(cdc, samp);

  // The crossing, when one was placed, the finer latency beside the ms.
  // The samples are timed from the press queue, so it's already from the
  // press. The footer follows, so the ending comma is needed.
  if (samp.latency().cross_us) {
    cdc.print(R"(    "cross_from_press_us": )");
    cdc.print(samp.latency().cross_us->count());
    cdc.println(",");
  }

  SendFooter(board, cdc);
}

void SendEndMsg(Board& board, TltPrint& serial_cdc, const Sampler& sampler,
                std::optional<std::string_view> range,
                const std::array<unsigned, report::kHistLen>& hist_counts,
                std::optional<std::string_view> histogram) {
  SendHeader(serial_cdc, "end");

  // Latencies, null for a transition that placed none
  serial_cdc.print(R"(    "latencies_ms": [)");
  constexpr auto last = kABTransitionsToTime - 1;
  for (auto i = 0u; i < kABTransitionsToTime; ++i) {
    if (const auto& latency = sampler.latencies()[i]; latency) {
      serial_cdc.print(latency->count());
    } else {
      serial_cdc.print("null");
    }
    if (i < last) {
      serial_cdc.print(", ");
    }
  }
  serial_cdc.println("],");

  // Why the null latencies have none, only when there are some
  if (const auto reason = EndLatencyFailName(sampler.latency_fails()); reason) {
    serial_cdc.print(R"(    "latency_fail_reason": ")");
    serial_cdc.print(*reason);
    serial_cdc.println(R"(",)");
  }

  // Range string as typed to user
  PrintStringOrNull(serial_cdc, "min_median_max", range);

  // Histogram bins
  serial_cdc.print(R"(    "bin_counts": [ )");
  constexpr auto kLastBin = report::kHistLen - 1;
  auto index = 0u;
  for (auto cnt : hist_counts) {
    serial_cdc.print(cnt);
    if (index < kLastBin) {
      serial_cdc.print(", ");
    }
    ++index;
  }
  serial_cdc.println("],");

  // Histogram string
  PrintStringOrNull(serial_cdc, "histogram", histogram);

  // The period the run's last presses were scheduled against, and whether
  // it's the selected rate's, an earlier test's fit, or this run's fit
  serial_cdc.print(R"(    "monitor_period_final_us": )");
  const RefreshModel& refresh = sampler.refresh_model();
  serial_cdc.print(static_cast<float>(refresh.final_period().count()));
  serial_cdc.println(",");
  serial_cdc.print(R"(    "monitor_period_final_source": ")");
  serial_cdc.print(PeriodSourceName(refresh.final_period_source()));
  serial_cdc.println(R"(",)");

  // Observed monitor refresh period, fit from the run's latest crossings.
  // Optional on the wire as a group: a run without a fit omits all four
  // rather than sending a placeholder period.
  // How to grade the fit is in the end schema's field descriptions.
  if (const auto& fit = refresh.fit(); fit) {
    serial_cdc.print(R"(    "observed_refresh_period_us": )");
    serial_cdc.print(static_cast<float>(fit->period.count()));
    serial_cdc.println(",");

    serial_cdc.print(R"(    "observed_refresh_resid_us": )");
    serial_cdc.print(static_cast<float>(fit->resid_rms.count()));
    serial_cdc.println(",");

    serial_cdc.print(R"(    "observed_refresh_frames": )");
    serial_cdc.print(fit->frames);
    serial_cdc.println(",");

    serial_cdc.print(R"(    "observed_refresh_crossings": )");
    serial_cdc.print(fit->used);
    serial_cdc.println(",");
  }

  SendFooter(board, serial_cdc);
}

void SendPostEndMsg(Board& board, TltPrint& cdc) {
  SendHeader(cdc, "post_end");
  SendFooter(board, cdc);
}

}  // namespace typing_latency_tester
