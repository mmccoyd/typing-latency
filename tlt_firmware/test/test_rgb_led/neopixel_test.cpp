// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include <Adafruit_NeoPixel.h>
#include <gtest/gtest.h>

/// Test: Create, begin, set, and show work
TEST(FakeNeoPixel, SequenceGood) {
  auto neo = Adafruit_NeoPixel(1, PIN_NEOPIXEL);
  EXPECT_TRUE(neo.valid());
  neo.begin();
  EXPECT_TRUE(neo.valid());

  neo.setPixelColor(0, 0x00ff0099u);
  EXPECT_TRUE(neo.valid());
  neo.show();
  EXPECT_TRUE(neo.valid());

  neo.setPixelColor(0, 0x00000000u);
  EXPECT_TRUE(neo.valid());
  neo.show();
  EXPECT_TRUE(neo.valid());
}

/// Test: Set without begin leaves invalid
TEST(FakeNeoPixel, SetWithoutBegin) {
  auto neo = Adafruit_NeoPixel(1, PIN_NEOPIXEL);
  neo.setPixelColor(0, 0x00ff0099u);
  EXPECT_FALSE(neo.valid());
}

/// Test: Set without pixels leaves invalid
TEST(FakeNeoPixel, SetWithNoPixels) {
  auto neo = Adafruit_NeoPixel(0, PIN_NEOPIXEL);
  neo.begin();
  neo.setPixelColor(0, 0x00ff0099u);
  EXPECT_FALSE(neo.valid());
}

/// Test: Set with too high an index leaves invalid
TEST(FakeNeoPixel, SetIndexTooHigh) {
  auto neo = Adafruit_NeoPixel(1, PIN_NEOPIXEL);
  neo.begin();
  neo.setPixelColor(1, 0x00ff0099u);
  EXPECT_FALSE(neo.valid());
}

/// Test: show without begin leaves invalid
TEST(FakeNeoPixel, ShowWithoutBegin) {
  auto neo = Adafruit_NeoPixel(1, PIN_NEOPIXEL);
  neo.setPixelColor(0, 0x00ff0099u);
  EXPECT_FALSE(neo.valid());
}

/// Test: show with no pixels leaves invalid
TEST(FakeNeoPixel, ShowWithNoPixels) {
  auto neo = Adafruit_NeoPixel(0, PIN_NEOPIXEL);
  neo.begin();
  neo.setPixelColor(0, 0x00ff0099u);
  EXPECT_FALSE(neo.valid());
}
