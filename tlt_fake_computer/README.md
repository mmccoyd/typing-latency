# Fake computer for testing

This creates a fake computer and display using an RP2350 and LED.
Typing '#' turns on the microcontroller LED,
typing backspace turns off the LED.

The fake allows testing for delays in the brightness sensing circuit
and confirmation of the final latency results.
The microcontroller is programmed with a
USB host interface that listens to the tester
and a USB device interface that forwards results to a real computer.

The host interface needs to be Full-Speed USB with 1 kHz polling
as that's expected for low latency typing
and is what the Typing Latency Tester tries to use.

For low volume HID, a PIO USB should suffice.
Leaving the native USB as the device interface
simplifies managing the fake board.

The time for an onboard LED brightness to ramp up or down is very brief.
So any measured slowness to the brightness increase or decrease
is from the sensing circuit.

## Input and output

The inputs expected in from the keyboard on the host port,
the actions desired for the LED based on the input,
and the outputs desired out on the device port, to the real computer, are:

-   Repeated occurrences of:
    -   Repeated occurrences of:
        -   HID `#` down → turn LED on white
        -   CDC data → forward out device port
        -   HID backspace down → turn LED off
    -   HID '|' up → flash LED blue for half a second
    -   CDC final report → forward out device port

Ignore other HID input, including the key up events.

A compile argument reverses the white brightness on/off states of the LED.
So start state is on white, '#' turns it off, and backspace turns it back on.

## Functionality

### Boot shows green LED briefly

When starting, show LED green for half a second and then turn it off.

### Keyboard HID input changes LED brightness

The main job of the fake is to simulate a computer and display
that changes display brightness based on keyboard (HID) input.

Flashing blue on '|', which occurs within the typed final report
from the keyboard, shows the developer that the test ended
in the expected way, with a report.

In handling its input from the keyboard,
the fake simulates both a delay in processing and a Hz rate timing
for the LED (display) refresh.
Both are set at compile time.

By default, they're:

```txt
kProcessDelay = 5 ms
kRefreshHz = 100 hz
```

The microcontroller clock zero time is the start of its
display refresh interval cadence.
When the fake gets a HID input from the keyboard,
it notes the time and decides what it needs to do to the LED.
At the next display update time after the end of the processing delay
it changes the LED.

When the input requires it to change the LED,
it can allow new HID events to pile up, without polling for them,
while it finishes its processing and refresh interval wait times.
That isn't good fidelity, but should be sufficient for a basic fake.
This means the HID to LED processing should be possible as single threaded.

### CDC pass through from keyboard to real computer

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
It can't drop any of the CDC traffic.
It also ensures that it doesn't get a backlog of data.

## Multicore or single threaded

Using the RP2350 multicore might simplify the code.
The tester we listen to is (currently) single core
and works hard to fully finish one task before starting another.
So multicore is likely not needed for good timing on the polling,
when we need to be doing the polling.
But it might simplify things.

## Firmware

### USB Device via native built-in USB hardware

CDC connection to data through to computer.

Using the built-in native USB hardware for simplicity
as flashing from the computer needs the native USB.

### USB Host via PIO

HID: needs to be capable of 1kHz polling as that's the standard for
low latency keyboards, and what the Typing Latency Tester advertises.
Doesn't need to handle high volume,
but once in the "ready to receive next keys" stage of the above
expected inputs plan,
does need to query close to on cadence, ideally.

CDC connection to receive latency results from keyboard/tester.

Using PIO.

-   D-: PIO pin `GPIO6`
-   D+: PIO pin `GPIO7`
-   5v: VBUS
-   GND: GND

### LED display

The Tiny RP2350 is wired as Red: 18, Green: 19, Blue: 20.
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

## Hardware

### Microcontroller and board

The `RP2350` is able to run dual device and host interfaces,
if PIO is used for one of them.

### Breadboard wiring

-   Micro USB connector → Row A → 1" jumper wire → Row B → MCU pin
-   USB D+ and D-: short wires, same length, and slightly twisted.
-   Look at 22 ohm series and 15k ohm pull-down resistors.

