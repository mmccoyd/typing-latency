// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "pal/rgb_led.h"

// No LED on the native host: calls do nothing

namespace typing_latency_tester::rgb_led {

void Setup(uint32_t color) { (void)color; }

void Color(uint32_t color) { (void)color; }

}  // namespace typing_latency_tester::rgb_led
