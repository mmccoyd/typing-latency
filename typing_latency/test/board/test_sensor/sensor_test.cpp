
// Test Sensor and SensorArduino
//
// SPDX-FileCopyrightText: 2025 Michael McCoyd
// SPDX-License-Identifier: MIT

#include "board/sensor.h"

#include <gtest/gtest.h>

// User of sensor
class TakesASensor {
 public:
  explicit TakesASensor(const Sensor& sensor) : sensor_(sensor) {}

  uint32_t UseSensor() const { return sensor_.Read(); }

 private:
  const Sensor& sensor_;
};

TEST(Sensor, PassAsBaseAndReturnAValue) {
  // Concrete class
  const SensorArduino sensor = SensorArduino(2);

  // Ensure it compiles, runs, and returns a value.
  auto fred = TakesASensor(sensor);
  uint32_t val = fred.UseSensor();
  // No test of value, as it could change if we update code
  (void)val;
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);

  if (RUN_ALL_TESTS())
    ;

  return 0;
}
