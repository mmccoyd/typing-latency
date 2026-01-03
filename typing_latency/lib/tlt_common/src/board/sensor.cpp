// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/sensor.h"

// For the concrete class SensorArduino, the ultimate back end might be
// the real Arduino library or our generic fake one.
#include <Arduino.h>

uint32_t SensorArduino::Read() const { return analogRead(pin_); }
