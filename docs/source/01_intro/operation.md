# Operation

<!-- vale Google.Will = NO -->
<!-- vale Google.Semicolons = NO -->

An overview of how the latency tester (a USB keyboard)
fits within normal USB typing may be helpful.
This is a big-picture overview;
a hands-on tutorial walk-through is in the
[use section](../04_use/basic.md).
This overview measures the latency of typing a pound sign, '#'.
The later [use](../04_use/basic.md) and [example](../06_examples/index.md) sections
measure typing backspace to remove a '#'.

## Overview assumptions and simplification

This overview assumes some things have already happened.
On the computer side,
it assumes that the input focus
is visible on the display
and is in an editor.
On the tester side,
it assumes the tester is plugged into USB
and the light sensor is observing the display where
the next typed key will change the brightness.

It also simplifies the process.
Most notably, it simplifies the typed test sequence to just a keypress, not
also a key release, and not multiple keys.
And it only types the test sequence once, instead of many times.

## Operation sequence

Here is an overview of what happens when you press the test button on the tester,
through to when you get the summary results and, optionally,
the detailed results.

There are two broad phases, labeled in the diagram and outlined here.

-   Type: The tester sends the keypress, and the computer processes it,
    shown in red.
-   Measure: The tester detects the brightness change and reports the latency,
    shown in blue.


```{pikchr} 01_intro/system_arch/system_overview.pikchr
:class: dark-light
:align: center
:alt: Conceptual layout of the tester, USB cable, computer, display, and sensor.
```

<!-- vale Google.Ordinal = NO -->

Type

1. You press the Test button. (The tester does stuff that we're omitting.)

2. The tester records the time on the microcontroller's clock and
adds a keypress for '#' (shift '3'),
the input,
to its outgoing USB queue.

3. USB poll

    -   Every 1,000th of a second (every millisecond)
        the computer's USB host subsystem
        checks with the keyboard (the tester)
        to learn what keys are held down.
        The cadence is set by the host USB controller clock's frame timer.
    -   The tester reports the '#' as down (pressed).
    -   The computer acknowledges that it has retrieved that state.

4. The tester starts recording the brightness values from its sensor,
with time stamps, from the microcontroller's clock,
as it now knows that the computer has the pressed key.
It keeps recording until it detects the brightness that shows
that the typing has reached the display.

5. The computer's operating system gets the keypress state,
does stuff, and sends it to the editor.

6. The editor does stuff and decides to change its display
picture.

7. The graphics card does stuff.

8. Every 100th of a second (every 10 milliseconds),
an update goes to the display,
based on the GPU's clock.

9. The display does stuff and changes the hardware panel's brightness.

Measure and report

10. The change in display brightness changes the voltage
    of the light sensor circuit.

11. The tester decides that
    the expected brightness change has reached the display.

12. The tester computes the latency
from when it added the keypress to its outgoing USB buffer
until that brightness change reached the display.

13. The tester clears its typing and types a report of the latency.
It types to remove the original keypress and then types
to send the report. (Each press and release of which trails
through the system, repeating the preceding steps.)

14. That report is added to the editor contents for the user to see.

15. The tester sends more detailed data over a separate
USB serial port channel to the computer.

16. The optional latency tester graph utility, if running,
gets that detailed data, creates a more detailed report
as a .png file, which can be viewed on the display,
and saves a data log.

## What was simplified

A bit of what was left out:

-   *Key release and longer sequences*:
    The tester types at least the key release as well, and may type more
    keypresses and releases as part of a test sequence.
    It waits until the computer acknowledges all of those
    before starting to monitor the brightness values.
    If the test sequence is typing a series of keys, such as '###',
    each key will percolate through the system separately, and
    the change in brightness values may show that.
-   *Preparation to learn expected brightness*:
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
    The diagram shows results from a prior test with five repetitions
    of the test sequence
    to illustrate reporting minimum, median, and maximum latencies
    and showing brightness traces for each repetition.
-   *Display update*:
    The "every 10 milliseconds" is for a 100 Hz display.
    For a 60 Hz display, it would be every 16.7 milliseconds;
    for 240 Hz, every 4 milliseconds.
-   *Detailed data reports after each test sequence*:
    When the tester decides the typing has reached the display,
    the tester sends a detailed brightness log
    to the computer to store or to show in the graphical report.
    But this is over the separate USB CDC channel, not one that shows
    up as typing.
-   *Graph utility live status line*:
    The graph utility maintains a live status line during each test.
    During the test it shows the recent latency, and after the test it
    shows the minimum, median, and maximum latencies.
