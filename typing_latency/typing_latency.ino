/* While button pressed, report light sensed and milliseconds.

Circuit:

- Pin A1 light sensor voltage in. Sensor wired from 3.3 to ground.
- Pin 12 Button to start test, pull down, pin to ground.
- Pin 13 LED built-in

- AdaFruit M0 Express should default to 1 kHz USB polling.
- Arduino Serial monitor seem 30 Hz. Or its time stamp is.

*/

#include <string.h>

#define BOUNCE_LOCK_OUT
#include <Bounce2.h>   // Debounce library with Button
#include "Keyboard.h"  // Arduino HID lib with Keyboard

#include "calibrate.h"

// Pins
const int kButtonPin = 12;
const int kSensorPin = A1; 

// State
Bounce2::Button button = Bounce2::Button();
int sensorValue = 0;


void setup() {
  // Button: pull up
  button.attach(kButtonPin, INPUT_PULLUP);
  button.setPressedState(LOW); 
  button.interval(30);

  // Keyboard
  Keyboard.begin();
}

// Samples light value several times, prints, averages and returns
int sample(int cnt) {
  Serial.println("--sample base--");
  int sum = 0;
  for (int i = 0; i < cnt; i++) {
    int light = analogRead(kSensorPin);
    sum += light;
    Serial.println(String("") + millis() + String("  ") + light);
  }
  int avg = int(sum / cnt);
  Serial.println(String("base ") + avg);
  Serial.println("--sample base end--");
  return avg;
}


// // Types our char(s) over USB.
// void typeIt() {
//   if (kSendStr) {
//     Keyboard.print(kMyStr);
//   } else {
//     Keyboard.write(kMyChar);
//   }
// }
//
// // Types backspace(s) to remove our char(s) over USB.
// void removeIt() {
//   if (kSendStr) {
//     for (int i = 0; i < kMyStrLen; i++) {
//       Keyboard.write(KEY_BACKSPACE);
//     }
//   } else {
//     Keyboard.write(KEY_BACKSPACE);
//   }
// }

// Test an add plus remove
void type() {
  // Log
  Serial.println(String() + millis() + String("--Start--"));

  // Find best char
  const typing_latency_tester::ReplaceChar test_char = 
      typing_latency_tester::ReplaceChar::Create(kSensorPin);

  // Log
  Serial.println(String() + millis() + String("--Start send--"));

  // Send key
  int sent = millis();
  int seen = 0;
  Keyboard.write(test_char.the_char);

  // Log
  Serial.println(String() + millis() + String("--usb buffer loaded"));

  // Wait to see it
  typing_latency_tester::MinMax expect = test_char.min_max;
  int kLimit = 8000;
  int rep = 0;
  for (; rep < kLimit; rep++) {
    int light = analogRead(kSensorPin);
    Serial.println(String() + millis() + String("  ") + light);
    if (expect.Contains(light)) {
      seen = millis();
      break;
    }

  }
  if (rep == kLimit) {
    Serial.println("<< hit limit>>");
    seen = millis();
  }
  // Get delay
  int delay = seen - sent;

  // Show some trailing light values
  Serial.println("--seen--");
  for (int i = 0; i < 20; i++) {
    int light = analogRead(kSensorPin);
    Serial.println(String() + millis() + String("  ") + light);
  }

  // Send backspace
  Keyboard.write(KEY_BACKSPACE);
  int backSent = millis();
  int expectGone = backSent + int(delay * 1.3);

  // Show some trailing light values
  Serial.println("--trail after remove--");
  while (millis() < expectGone) {
  // for (int i = 0; i < 450; i++) {
    int light = analogRead(kSensorPin);
    Serial.println(String() + millis() + String("  ") + light);
  }

  // Report: Serial
  Serial.println(String("delay ") + delay);
  // Report: Keyboard
  Keyboard.print(String("     ") + delay + String("  "));
}

void loop() {
  // Read button and sensor
  button.update();
  
  if (button.pressed()) {  // isPressed(): down now, pressed(): was pressed.

    // Debug ms and sensor
    // sensorValue = analogRead(kSensorPin);
    // Serial.print(millis());
    // Serial.print("  ");
    // Serial.println(sensorValue);

    type();
    
  }
}
