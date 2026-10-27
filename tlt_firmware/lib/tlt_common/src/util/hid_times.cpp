// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util/hid_times.h"

namespace typing_latency_tester {

void HidTimes::PrintJson(TltPrint& out, bool trailing_comma) const {
  // que_from_refresh sent before que_timestamp, as it's the period prior
  out.print(R"(    "hid_press_que_from_refresh_us": )");
  out.print(static_cast<uint32_t>(press_delta_mod_refresh_us.count()));
  out.println(",");

  out.print(R"(    "hid_press_que_timestamp_us": )");
  out.printU64(press_us.count());
  out.println(",");

  out.print(
      R"(    "hid_press_ack_from_press_us":    )");  // likely three digits
  out.print(static_cast<uint32_t>(press_ack_delay_us.count()));
  out.println(",");

  out.print(R"(    "hid_press_ack_frame":           )");  // up to four digits
  out.print(static_cast<uint32_t>(press_ack_frame));
  out.println(",");

  out.print(R"(    "hid_release_que_from_press_us":  )");  // same
  out.print(static_cast<uint32_t>(release_delay_us.count()));
  out.println(",");

  out.print(R"(    "hid_release_ack_from_press_us": )");  // likely four digits
  out.print(static_cast<uint32_t>(release_ack_delay_us.count()));

  if (trailing_comma) {
    out.println(",");
  } else {
    out.println();
  }
}

}  // namespace typing_latency_tester
