// Test our fake Adafruit_NeoPixel
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-identifier: MIT

#include <Adafruit_NeoPixel.h>
#include <gtest/gtest.h>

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

TEST(FakeNeoPixel, SetWithoutBegin) {
  auto neo = Adafruit_NeoPixel(1, PIN_NEOPIXEL);
  neo.setPixelColor(0, 0x00ff0099u);
  EXPECT_FALSE(neo.valid());
}

TEST(FakeNeoPixel, SetWithNoPixels) {
  auto neo = Adafruit_NeoPixel(0, PIN_NEOPIXEL);
  neo.begin();
  neo.setPixelColor(0, 0x00ff0099u);
  EXPECT_FALSE(neo.valid());
}

TEST(FakeNeoPixel, SetIndexTooHigh) {
  auto neo = Adafruit_NeoPixel(1, PIN_NEOPIXEL);
  neo.begin();
  neo.setPixelColor(1, 0x00ff0099u);
  EXPECT_FALSE(neo.valid());
}

TEST(FakeNeoPixel, ShowWithoutBegin) {
  auto neo = Adafruit_NeoPixel(1, PIN_NEOPIXEL);
  neo.setPixelColor(0, 0x00ff0099u);
  EXPECT_FALSE(neo.valid());
}

TEST(FakeNeoPixel, ShowWithNoPixels) {
  auto neo = Adafruit_NeoPixel(0, PIN_NEOPIXEL);
  neo.begin();
  neo.setPixelColor(0, 0x00ff0099u);
  EXPECT_FALSE(neo.valid());
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);

  if (RUN_ALL_TESTS())
    ;

  return 0;
}
