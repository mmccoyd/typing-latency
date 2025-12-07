// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include "board/sensor.h"

#include <Arduino.h>

uint32_t SensorArduino::Read() { return analogRead(pin_); }
