/* While button pressed, report light sensed and milliseconds.

Circuit:

- Pin A1 light sensor voltage in. Sensor wired from 3.3 to ground.
- Pin 12 Button to start test, pull down, pin to ground.
- Pin 13 LED built-in

- AdaFruit M0 Express should default to 1 kHz USB polling.
- Arduino Serial monitor seem 30 Hz. Or its time stamp is.

*/

#define BOUNCE_LOCK_OUT
#include <Bounce2.h>   // Debounce library with Button
#include <Keyboard.h>  // Arduino HID lib with Keyboard

#include "pattern.h"
#include "sampler.h"
#include "probe.h"
#include "util.h"

// Pins. Update these for your board and preferred wire routing
const int kSensorPin = A3;  // Typically A0 to A4
const int kButtonMainPin = 2;

// State
Bounce2::Button button = Bounce2::Button();
int sensorValue = 0;


void setup() {
  // Button: pull up
  button.attach(kButtonMainPin, INPUT_PULLUP);
  button.setPressedState(LOW);
  button.interval(30);

  // Keyboard
  Keyboard.begin();
}

void log_msg(const String& msg) {
  Serial.print(millis());
  Serial.print(" ");
  Serial.println(msg);
}

void log_int(int val) {
  Serial.print(millis());
  Serial.print(" ");
  Serial.println(val);
}

// Test an add plus remove
void type() {
  log_msg("--Start--");

  // Find best char
  const Pattern* pat = new PatternHash();
  Probe probe = Probe::Create(pat, kSensorPin);
  pat->PrePosition();

  log_msg("--Start send--");

  // Create pattern A
  int sent = millis();
  int seen = 0;
  pat->CreateA();
  log_msg("--usb buffer loaded");

  // Wait to see A
  MinMax expect = probe.min_max_a;
  int kLimit = 8000;
  int rep = 0;
  for (; rep < kLimit; rep++) {
    int light = analogRead(kSensorPin);
    log_int(light);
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

  // Show some trailing light values  // TODO remove as same as next
  Serial.println("--seen--");
  for (int i = 0; i < 20; i++) {
    int light = analogRead(kSensorPin);
    log_int(light);
  }

  // Create pattern B
  // TODO need an expect for B
  pat->CreateB();
  int backSent = millis();
  int expectGone = backSent + int(delay * 1.3);

  // Show some trailing light values
  Serial.println("--trail after remove--");
  while (millis() < expectGone) {
    int light = analogRead(kSensorPin);
    log_int(light);
  }

  pat->Restore();

  // Report light ranges
  Serial.print("Pattern A: ");
  probe.min_max_a.SerialPrint();
  Serial.print("\nPattern B: ");
  probe.min_max_b.SerialPrint();
  Serial.println();
  probe.min_max_a.KeyboardPrint();
  probe.min_max_b.KeyboardPrint();

  // Report: Serial
  Serial.println(String("delay ") + delay);
  // Report: Keyboard
  Keyboard.print(String("   ") + delay + String("    "));
}
// int cnt = 0;

void loop() {
  // Read button and sensor
  button.update();

  if (button.pressed()) {  // isPressed(): down now, pressed(): was pressed.
    Serial.println("");
    log_msg("in if pressed");

    // Debug ms and sensor
    // sensorValue = analogRead(kSensorPin);
    // Serial.print(millis());
    // Serial.print("  ");
    // Serial.println(sensorValue);


    // if (cnt == 0) {
    //   pat.PreClear();
    // }
    // if (cnt == 1) {
    //   pat.Write();
    // }
    // if (cnt == 2) {
    //   pat.Clear();
    // }
    // ++cnt;
    // cnt %= 3;

    if (true) {
      Sampler sampler = Sampler(
        // new PatternHash(),
        // new PatternHash3(),
        new PatternBlock(),
        kSensorPin);

      sampler.Run();
    }

    //type();
    log_msg("   end of if pressed");
  }
}
