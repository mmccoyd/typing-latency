# Operation

An overview of how the latency tester and USB typing operate will be helpful.
This is a big-picture conceptual overview;
a hands-on tutorial walk-through will be later in the
[use section](../04_use/basic.md).

## Overview assumptions and simplification

This overview assumes some things have already happened.
On the computer side,
it assumes that the input focus is in an editor and is visible on the display.
On the tester side,
it assumes the tester is plugged into USB
and the light sensor is observing the display where
the next typed key will change the brightness.

It also simplifies the process.
Most notably, it simplifies the typed test sequence to just a key press, not
also a key release, and not multiple keys.
And it only types the test sequence once, instead of many times.

## Operation sequence

Here is an overview of what happens when you press the test button on the tester,
through to when you get summary results and, optionally,
detailed results.

There are two broad phases, labeled in the diagram and outlined below it.

-   Type: The tester sends the key press, and the computer processes it, shown in red.
-   Measure: The tester sees the brightness change and reports the latency, shown in blue.


```{pikchr} 01_intro/system_arch/system_overview.pikchr
:class: dark-light
:align: center
:alt: Conceptual layout of the tester, usb cable, computer, display, and sensor.
```

Type

1. You press the Test button. (The tester does stuff that we're omitting.)

2. The tester adds a KeyPress for '#' (shift '3'),
the input,
to its outgoing USB queue.

3. Every 1,000th of a second (every millisecond),
the computer's USB subsystem
checks with the keyboard (the tester)
to see what keys are currently pressed.
The computer sees the pressed '#'
and acknowledges to the keyboard that the
computer got that pressed state.

4. The tester starts watching the brightness values from its sensor,
as it now knows that the computer has what was typed.
It keeps watching until it sees the brightness that indicates
that the typing has reached the display.

5. The computer's OS gets the key press state,
does stuff, and sends it to the editor.

6. The editor does stuff and decides to change its display
picture.

7. The graphics card does stuff.

8. Every 60th of a second (every 16.7 milliseconds),
an update goes to the display.

9. The display does stuff changes its hardware panel's brightness.

Measure and report

10. The tester's light sensor
sees the changing brightness of the display's photons.

11. The tester decides that 
    the typing has reached the display.

12. The tester computes the latency
from when it added the key press to its outgoing USB buffer
until that key reached the display.

13. The tester sends a report of that latency,
by typing to remove the original key press and then typing
to send the report. (Each press and release of which trails
through the system, repeating the above steps.)

14. That report is displayed to the user in the editor.

15. The tester sends more detailed data over a separate
USB channel to the computer.

16. The optional latency tester graph utility, if running,
gets that detailed data, creates a more detailed report
as a .png file, which can be viewed on the display,
and saves a data log.

## What was simplified

A little bit of what was left out:

-   *Key release and longer typing*:
    The tester types at least the key release as well, and may type more
    key presses and releases as part of a test sequence.
    It waits until all of those are acknowledged by the computer
    before turning to monitoring the brightness values.
    If the test sequence is typing a series of keys, such as '###',
    each key will percolate through the system separately, and
    the change in brightness values may show that.
-   *Set up to learn expected brightness*:
    To learn the expected brightness, the tester observes
    the starting brightness, types, waits, and observes
    what it assumes
    is the brightness with the typing on the display.
    Then it types to clean up the display, waits,
    and then runs the latency part of the test.
-   *Multiple iterations*:
    The tester measures latency for multiple repetitions of the test sequence,
    not just once as above,
    and sends one final report.
-   *Display update*:
    The above "every 16.7 milliseconds" is for a 60 Hz display.
    For a 100 Hz display, it would be every 10 milliseconds;
    for 240 Hz, every 4 milliseconds.
-   *Detailed data reports after each test sequence*:
    When it decides the typing has reached the display,
    the tester sends a detailed brightness log
    to the computer to store or to show in the graphical report.
    But this is over the separate USB CDC channel, not one that shows
    up as typing.
    When the final typed report is sent,
    a more detailed version is also sent over the CDC channel
    for the optional graph and logging utility.



