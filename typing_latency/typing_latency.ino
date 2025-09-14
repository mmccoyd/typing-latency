/* While button pressed, report light sensed and milliseconds.

Circuit:

- Pin A1 light sensor voltage in. Sensor wired from 3.3 to ground.
- Pin 12 Button to start test, pull down, pin to ground.
- Pin 13 LED built-in

- AdaFruit M0 Express should default to 1 kHz USB polling.
- Arduino Serial monitor seem 30 Hz. Or its time stamp is.

*/

#define BOUNCE_LOCK_OUT // For Bounce2
#include <Bounce2.h>   // Debounce library with Button
#include "Keyboard.h"  // Arduino HID lib with Keyboard

// Pins
const int buttonPin = 12;
const int sensorPin = A1; 
const int ledPin = 13;

// State
Bounce2::Button button = Bounce2::Button();
int sensorValue = 0;
int ledState = HIGH;

void setup() {
  // LED
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, ledState);

  // Button: pull up
  button.attach(buttonPin, INPUT_PULLUP);
  button.setPressedState(LOW); 
  button.interval(30);

  // Keyboard
  Keyboard.begin();
}


/* 
  On a ARM Cortex M0+ @ 48 MHz
  this loop has the following timings:

  .1 ms to 
  - Read button and sensor
  - If button down
    - Spam millis and sensor to serial

  2 ms to
  - Read button and sensor
  - If button down
    - Serial println millis()
    - Keyboard press and release 'X'   (putting it in the out buffer)
  With button down and OS x keyboard focus on 
  - The Arduino serial monitor which is ignoring it.
  - Or a OS X terminal window showing the x's.
  That timing holds even if done for a minute,
  and the serial log stops when the button is release.
  Though the terminal runs on with output for around 10 seconds more.

*/
void loop() {
  // Read button and sensor
  button.update();
  sensorValue = analogRead(sensorPin);
  
  if (button.isPressed()) {  // isPressed(): down now, pressed(): was pressed.
    // Debug ms and sensor
    Serial.print(millis());
    Serial.print("  ");
    Serial.println(sensorValue);
    
    // Type
    Keyboard.press('X');  // into the buffer
    Keyboard.release('X');  // into the buffer
    //.press(KEY_BACKSPACE);
    //.release(KEY_BACKSPACE);

    // Swap LED state
    // ledState = !ledState;
    // digitalWrite(ledPin, ledState);
  }
}
