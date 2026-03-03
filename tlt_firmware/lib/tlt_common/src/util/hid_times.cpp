// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util/hid_times.h"

namespace typing_latency_tester {

void HidTimes::PrintJson(TltPrint& out, bool trailing_comma) const {
  out.print(R"(    "press_us": )");
  out.print(press_us.count());
  out.println(",");

  out.print(R"(    "press_delta_mod_refresh_us": )");
  out.print(press_delta_mod_refresh_us.count());
  out.println(",");

  out.print(R"(    "hid_press_ack_delay_us":    )");  // likely three digits
  out.print(press_ack_delay_us.count());
  out.println(",");

  out.print(R"(    "hid_release_delay_us":      )");  // same
  out.print(release_delay_us.count());
  out.println(",");

  out.print(R"(    "hid_release_ack_delay_us": )");  // likely four digits
  out.print(release_ack_delay_us.count());

  if (trailing_comma) {
    out.println(",");
  } else {
    out.println();
  }
}

}  // namespace typing_latency_tester
