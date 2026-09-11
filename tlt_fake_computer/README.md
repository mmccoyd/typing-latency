# Fake computer for testing

This creates a fake computer and display using an RP2350 and LED
as a reliably timed "computer" to validate the tester's accuracy.
Typing '#' or backspace changes the microcontroller LED brightness.
Status: It's just started, with only a skeleton firmware built.

The microcontroller-based "computer" allows checking for
delays in the brightness sensing circuit
and confirming the final latency results.
The time for an onboard LED brightness to ramp up or down is very brief.
So any measured slowness to the brightness increase or decrease,
once a change starts, is from the sensing circuit.

## Terms

Physical hardware

-   `native-connector`: USB connector on the Pimoroni Tiny 2350,
    that the Tiny solders to the RP2350 silicon's native USB pins.
-   `PIO-connector`: USB connector on the breadboard,
    that the fake creates a PIO-based USB on.

USB role

-   `host port`: Fake's connection as a USB:host, to the tester.
-   `device port`: Fake's connection as a USB:device, to the real computer.

## Overview

The fake connects as a USB:host to the Typing Latency Tester,
so the tester can type on the fake,
and as a USB:device to a real computer,
so the fake can forward the tester's results.

The fake is implemented with a Pimoroni Tiny 2350
wired on a breadboard to a PIO-connector for the USB:host.

The native-connector is used for the USB:device, to the real computer,
as doing otherwise complicates flashing the fake board's firmware.
The PIO-connector is used for the USB:host, to the tester,
which should have low HID volume.

The USB:host provided to the tester
is a Full-Speed USB with 1 kHz polling,
as that's expected for low latency typing
and is what the tester tries to use.

For simplicity,
while processing existing host port data or waiting to update its LED,
the fake can pause its USB:host HID and CDC polling for additional data.

## LED

To allow testing with increasing or decreasing brightness,
the fake has a dark mode and a light mode.

The fake's job is to manage what's under the tester's sensor, the LED.
On a real computer, under the sensor is a bit of screen text.
For simplicity all we care about is if that bit of text
is empty `SPACE` or has something `CHAR`.

`SPACE` is the normal "no character has been typed" state.
`CHAR` is the "a character has been typed" state.
For each, there is a `SPACE` and a `CHAR` color.

Dark mode has:

-   `SPACE` = LED off
-   `CHAR` = LED on white

Light mode has:

-   `SPACE` = LED on white
-   `CHAR` = LED off

A compile argument sets the mode.
The on states use a medium brightness level, controlled
by a code constant.

## Input, actions, and output

The fake handles retrieving two types of polled data
from the tester: its CDC data and its HID keyboard data.

-   CDC data is forwarded to the real computer as is.
-   HID data drives LED brightness and color changes.

The general pattern of CDC and HID data polled from the tester
and the actions the fake takes are:

-   Repetitions of a latency test consisting of:
    -   CDC "starting" data → forward
    -   Repetitions of typing and deleting consisting of:
        -   HID `#` down → set LED to `CHAR`
        -   Possible CDC data → forward
        -   HID `backspace` down → set LED to `SPACE`
    -   HID `|` down → flash LED blue for half a second
        then back the LED's state just prior to the flash
    -   CDC final report → forward

Ignore other HID input, including the key up events.

The CDC data and the HID '#', backspace, or '|' data may occur in other
orders, but the actions are always as above.

Flashing blue on '|', which occurs within the typed final report
from the keyboard, shows the developer that the test ended
in the expected way, with a report.

The polling for the CDC final report
may be delayed until after the blue flash finishes.
Not great fidelity, but fine for what we need.
This is only an issue if the USB stacks object to it.

The CDC starting data is always provided by the tester.
But the CDC data after the `#` and the final CDC data
only occur if a sufficient brightness change is seen.
If the brightness doesn't change enough,
the tester types a report starting with
"Not enough brightness separation,"
which doesn't include the '|',
and in that case the tester doesn't send the final CDC report.

## Functionality

### Boot shows green LED briefly

When starting, the LED shows green for half a second,
to show its alive, and is then set to `SPACE`.

### Keyboard HID input changes LED brightness

The fake's first job is to simulate a computer and display
that changes display brightness based on keyboard (HID) input.

In handling its input from the keyboard,
the fake simulates both a delay in processing and a refresh-rate cadence
for the LED (display).
Both are set at compile time.

By default, they're:

```txt
kProcessDelay = 5 ms
kRefreshHz = 100 Hz
```

The microcontroller clock zero time is the start of
the display refresh interval cadence.
When the fake gets a HID input from the keyboard,
it notes the time and decides what it needs to do to the LED.
At the next display update time after the end of the processing delay
it changes the LED.
With the above defaults, the delay could range from 5 ms to 15 ms.

When the input requires a delay before changing the LED,
the fake can pause the HID and CDC polling
until it finishes its processing and refresh interval wait times.
That isn't good fidelity, but is sufficient for a basic fake.

### CDC pass-through from keyboard to real computer

The fake's second job is to
forward any CDC data from the tester, on the host port,
to the computer, on the device port.

This data is the tester's results from
measuring the latency of the fake's LED brightness changes,
which need to reach the computer for analysis.
On the computer this forwarded data is retrieved by either
a serial port logger or the Typing Latency Tester graph utility.

The CDC data is forwarded before acknowledging it to
ensure that the fake can be idle when it next needs to process
incoming HID data.
It also ensures that the fake doesn't get a backlog of data.

As with the HID data, the fake can pause polling for more HID or CDC
data while it's processing existing data.

The fake doesn't drop any CDC data that the tester tries to send.

## Firmware

### USB device via native built-in USB hardware

CDC connection to pass tester's results through to the real computer.

Using the native built-in USB hardware for simplicity,
as flashing from the computer requires the native USB.

### USB host via PIO

HID: capable of 1 kHz polling as that's the standard for
low latency keyboards, and what the Typing Latency Tester advertises.
Doesn't need to handle high volume.
But once in the "ready to receive next keys" stage
of the above expected-inputs plan,
polling is kept close to on-cadence.

CDC connection to receive latency results from the keyboard/tester.

Using PIO.

-   D-: PIO pin `GPIO6`
-   D+: PIO pin `GPIO7`
-   5v: VBUS
-   GND: GND

### LED display

The fake display is the Tiny 2350's onboard RGB LED.
Those LEDs are wired as Red: 18, Green: 19, and Blue: 20.
Each of which is active low, turned on when the pin is low.

### USB registration

The fake reports itself as `tlt fake computer`.

### Building

For the build and flash workflow, see `docs/how_to_build_in_terminal.md`.

## Tests

The fake has a modest native test harness to check the basic build
and the features that can be tested on the development machine.

## Flashing

Flashing is normal as the USB device port is the native built-in one.

## Breadboard wiring

-   Micro USB connector → Row A → 1" jumper wire → Row B → MCU pin
-   USB D+ and D-: short wires, same length, and slightly twisted.
-   Look at 22 ohm series and 15k ohm pull-down resistors.

