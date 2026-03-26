# Operation

An overview of how the tester operates will be helpful.

This overview assumes some things happened earlier.
On the computer side
it assumes input focus is in an editor whose window is on screen.
On the tester side it assumes
that the tester is plugged into USB,
that it knows what brightness there will be when the
key press reaches the display,
and that the light sensor is observing the display where
the next typed key will change the brightness.

It also simplifies the process. 
Most notably it simplifies the typed test sequence to just a key press, not
also a key release, and not additional keys.
And it only types the test sequence once, instead of many times.

Here is what happens when you press the test button on the tester,
through when you get some summary results.

```{image} /_static/intro/system_overview.svg
:class: dark-light
:align: center
:alt: Conceptual layout of the tester, usb cable, computer, screen, and sensor.
```

You press the Test button

The tester puts a KeyPress for '#' in its outgoing USB buffer.

Every millisecond, the USB part of the computer OS checks if there is
anything new from the keyboard (the tester).
It sees the new '#' and acknowledges that it got it to the keyboard.

The tester starts watching the brightness values from its sensor,
as knows the computer got what it needed to type.
It will keep watching until it sees the brightness that tells it
the typing reached the display.

The OS main part gets told by its USB subsystem that a key was pressed
and it does stuff with that and sends it to the editor. 

The editor does stuff and decides to change its display
picture.

The graphics card does stuff and does an update to the display.

The display does stuff and causes its hardware panel to change brightness.

The tester's monitoring of display brightness
sees changes to the brightness that show the typing reached
the display.

The tester figures out the latency from when it queued the key press
until that press reached the display. 

The tester sends a report of that latency.
by typing to remove the original key press and typing even more
to type out the report.

That report reaches the display for the user to see.
Skipping all the many USB, OS, editor, graphics, and display steps that takes.



## What was simplified

A little bit of what was left out:

-   *Key release and longer typing*:
    The tester types at least the key release as well and may type more
    key press and releases as part of a test sequence.
    It waits until all of those are acknowledged by the computer
    before turning to monitoring the brightness values.
    The multiple typing events can make the brightness values
    show stages of response.
-   *Setup to learn expected brightness*:
    To learn the expected brightness, the tester observes
    the starting brightness, types, waits, and observes what it assumes
    is the brightness with the typing on the display.
    Then it cleans that up on display and does the latency part of the test.
-   *Multiple iterations*:
    The tester measures the latency multiple times
    and sends one final report. 
-   *Detailed data reports*:
    When it decides the typing reached the display,
    the tester sends a detailed record of that brightness log
    to the computer to store or to show in the graphical report.
    But this is over the separate USB CDC channel, not one that will show
    up as typing.
    When the final typed report is ready,
    a more detailed version is also send over the CDC channel
    for the optional graph and logging utility.
-   *Graph and Log*:
    If you run this, it will listen for the more detailed reports,
    save data to disk for you and create a nice graph of the test.



