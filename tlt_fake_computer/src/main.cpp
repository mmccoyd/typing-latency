// Simulate a computer and display for the Typing Latency Tester
//
// SPDX-FileCopyrightText: 2026 Michael McCoyd
// SPDX-License-Identifier: MIT

// Phase 2 of the firmware (see DEV_PHASES.md):
//
// -   On boot the LED flashes green for 500 ms, then sits at SPACE.
// -   SPACE = LED off in dark mode—the default until the mode flag
//     lands in phase 7.
// -   USB enumerates as a CDC device named "tlt fake computer".
// -   Later stages add: HID host, scheduler, and CDC pass-through.

#include <Arduino.h>
// Pull Adafruit_TinyUSB into the link so the core's auto-instantiated
// `SerialTinyUSB` CDC enumerates.
// Don't drop this include "because nothing uses it".
// Without it the device flashes
// but the host sees no class descriptors and never enumerates.
#include <Adafruit_TinyUSB.h>

// Tiny 2350 on-board RGB LED. Pins are active-low.
constexpr uint8_t kRedPin = 18;
constexpr uint8_t kGreenPin = 19;
constexpr uint8_t kBluePin = 20;

constexpr uint16_t kBootGreenMs = 500;

// LED: Off on all channels. HIGH releases the active-low driver.
static void ledOff() {
    digitalWrite(kRedPin, HIGH);
    digitalWrite(kGreenPin, HIGH);
    digitalWrite(kBluePin, HIGH);
}

// LED: Drive one channel, leave the others released.
static void ledOnly(uint8_t pin) {
    ledOff();
    digitalWrite(pin, LOW);
}

void setup() {
    // LED: off and pin config
    pinMode(kRedPin, OUTPUT);
    pinMode(kGreenPin, OUTPUT);
    pinMode(kBluePin, OUTPUT);
    ledOff();

    // CDC device is `SerialTinyUSB` (auto-instantiated by the core).
    // Phase 6 reads from it; phase 8 decides PID/VID.

    // Boot signal: green for 500 ms, then SPACE = LED off (dark mode).
    ledOnly(kGreenPin);
    delay(kBootGreenMs);
    ledOff();
}

void loop() {
    // Phase 2: nothing to do here. Phases 3+ add scheduler and HID work.
}
