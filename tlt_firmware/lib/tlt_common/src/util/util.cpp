// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "util.h"

#include <Adafruit_USBD_CDC.h>

#include "board/keyboard.h"

namespace typing_latency_tester {

bool operator<(const MinMax& lhs, const MinMax& rhs) {
  if (lhs.min != rhs.min) {
    return lhs.min < rhs.min;
  }
  return lhs.max < rhs.max;
}

void MinMax::SerialPrint() const {
  SerialTinyUSB.print("MinMax[");
  SerialTinyUSB.print(min);
  SerialTinyUSB.print(", ");
  SerialTinyUSB.print(max);
  SerialTinyUSB.print("]");
}

void MinMax::SerialShort() const {
  SerialTinyUSB.print("[");
  SerialTinyUSB.print(min);
  SerialTinyUSB.print(", ");
  SerialTinyUSB.print(max);
  SerialTinyUSB.print("]");
}

void MinMax::TypeShort() const {
  keyboard.Type("[");
  keyboard.FormatAndType(min);
  keyboard.Type(" ");
  keyboard.FormatAndType(max);
  keyboard.Type("]");
}

}  // namespace typing_latency_tester
