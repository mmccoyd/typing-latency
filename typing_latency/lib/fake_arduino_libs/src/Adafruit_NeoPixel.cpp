// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "Adafruit_NeoPixel.h"

#include <cstdio>

void Adafruit_NeoPixel::setPixelColor(uint16_t n, uint32_t c) {
  if (n_ == 0 || !began_) {
    printf("\nLED: error: setPixelColor() called with n=0 or not begun\n");
    valid_ = false;
    return;
  }
  if (n >= n_) {
    printf("\nLED: error: setPixelColor() called with n >= initialized n\n");
    valid_ = false;
    return;
  }
  color_ = c;
}

void Adafruit_NeoPixel::show() {
  if (n_ == 0 || !began_) {
    printf("\nLED: error: show() called with n=0 or not begun\n");
    valid_ = false;
    return;
  }
  printf("\nLED: %.8X\n", color_);
}
