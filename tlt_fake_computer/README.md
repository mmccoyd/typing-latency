# Fake computer for testing

This creates a fake computer and display using an RP2350 and LED.
Typing '#' or backspace switches the microcontroller LED between
off and on, or the reverse.

The fake allows testing for delays in the brightness sensing circuit
and confirmation of the final latency results.
The microcontroller firmware creates a
USB host interface that listens to the tester
and a USB device interface that forwards results to a real computer.

The host interface to the tester (keyboard) 
needs to be Full-Speed USB with 1 kHz polling
as that's expected for low latency typing
and is what the Typing Latency Tester tries to use.

As the HID volume should be low, a PIO USB host port should suffice.
This leaves the native USB as the device port,
which simplifies managing the fake board.

The time for an onboard LED brightness to ramp up or down is very brief.
So any measured slowness to the brightness increase or decrease
is from the sensing circuit.

## LED

To allow testing with increasing or decreasing brightness,
the fake has a dark mode and a light mode.
For each, there is a `SPACE` and a `CHAR` color.
`SPACE` is the normal "no character has been typed" state.
`CHAR` is the "a character has been typed" state.

Dark mode has:

-   `SPACE` = LED off
-   `CHAR` = LED on white

Light mode has:

-   `SPACE` = LED on white
-   `CHAR` = LED off

A compile argument sets the mode.
The on states use a medium brightness level, controlled
by a code constant.

## Input and output

The inputs expected in from the keyboard on the host port,
the actions desired for the LED based on the input,
and the outputs desired out on the device port, to the real computer, are:

-   Repeated occurrences of:
    -   CDC "starting" data → forward out device port
    -   Repeated occurrences of:
        -   HID `#` down → set LED to `CHAR`
        -   CDC data → forward out device port
        -   HID backspace down → set LED to `SPACE`
    -   HID '|' down → flash LED blue for half a second 
        then to what it was just before
    -   CDC final report → forward out device port

Ignore other HID input, including the key up events.

Flashing blue on '|', which occurs within the typed final report
from the keyboard, shows the developer that the test ended
in the expected way, with a report.

It's okay that the polling for the CDC final report
is delayed until after the blue flash finishes.
Not great fidelity, but fine for what we need.
The only issue is if the USB stacks object to that.

## Input dependencies

The CDC starting data is always sent.
But the CDC data after the `#` and the final CDC data
are only sent if a sufficient brightness change is seen.
If the brightness doesn't change enough,
the tester types a report starting with
"Not enough brightness separation," that doesn't
include the '|', and it doesn't send the final CDC report.

## Functionality

### Boot shows green LED briefly

When starting, show LED green for half a second
and then set it to `SPACE`.

### Keyboard HID input changes LED brightness

The main job of the fake is to simulate a computer and display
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
the fake can pause the HID polling
until it finishes its processing and refresh interval wait times.
That isn't good fidelity, but should be sufficient for a basic fake.
This means the HID to LED processing should be possible as single-threaded.

### CDC pass-through from keyboard to real computer

The fake forwards any incoming data from its CDC host port, from the keyboard,
to go out its CDC device port, to the computer.
That connection should complete the forwarding out the device port before
acknowledging the last data coming in on its host port.

This serves to get the CDC test result data from the tester
on to a real computer that can store it.
For that, the fake implements a USB device interface
that connects to a real computer's host interface
running a serial port logger or the Typing Latency Tester graph utility.
Forwarding the CDC data before acknowledging it
ensures the fake can be idle when it next needs to process
incoming HID data.
It also ensures that it doesn't get a backlog of data.
As it shouldn't be dropping any of the CDC traffic.

## Multicore or single-threaded

Using the RP2350 multicore might simplify the code.
The tester we listen to is (currently) single core
and works hard to fully finish one task before starting another.
So multicore is likely not needed for good timing on the polling,
when we need to be doing the polling.
But it might simplify things.

## Firmware

### USB device via native built-in USB hardware

CDC connection to pass tester's results through to the real computer.

Using the built-in native USB hardware for simplicity,
as flashing from the computer requires the native USB.

### USB host via PIO

HID: needs to be capable of 1 kHz polling as that's the standard for
low latency keyboards, and what the Typing Latency Tester advertises.
Doesn't need to handle high volume.
But once in the "ready to receive next keys" stage
of the above expected-inputs plan,
polling needs to be kept close to on-cadence, ideally.

CDC connection to receive latency results from keyboard/tester.

Using PIO.

-   D-: PIO pin `GPIO6`
-   D+: PIO pin `GPIO7`
-   5v: VBUS
-   GND: GND

### LED display

The Tiny 2350 is wired as Red: 18, Green: 19, Blue: 20.
Each active low, turned on when pin is low.

### USB registration

Reports itself as `tlt fake computer`.

### Resources

Adafruit developed some code for their
Feather `RP2040` with USB Host board
to do the PIO on the second port.
It puts the host on two GPIO pins.
That might be useful.
See [sekigon-gonnoc/Pico-PIO-USB](
https://github.com/sekigon-gonnoc/Pico-PIO-USB).

## Tests

The fake has a modest native test harness to check the basic build
and the features that can be tested on the development machine.

## Flashing

Flashing is normal as the USB device port is the native built-in one.

## Breadboard wiring

-   Micro USB connector → Row A → 1" jumper wire → Row B → MCU pin
-   USB D+ and D-: short wires, same length, and slightly twisted.
-   Look at 22 ohm series and 15k ohm pull-down resistors.

