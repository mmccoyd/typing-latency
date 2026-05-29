# Accuracy

We don't yet have a reference fake-computer to verify the tester's accuracy,
though finishing the microcontroller plus LED fake is next on our list.

In the interim, 
the USB queuing and acknowledgment graph with a
[100 Hz](../06_examples/index.md)
assumed monitor
refresh rate gives an indication of how well your board's clock
tracks with the computer's USB clock.
High speed USB relies on having a very accurate clock,
so your computer's USB clock is likely more accurate than needed here.
So the microcontroller clock not drifting from the USB clock
goes toward answering whether the milliseconds the tester is using
are real milliseconds.
You can create that graph with a 100 Hz refresh rate
even if that isn't your monitor's real refresh rate.

That same graph also shows how well the tester does at least at orchestrating
keypresses to span the refresh interval.
Which goes a bit toward whether the tester is likely to be timing 
the right things.
The latencies themselves are just elapsed times from that,
which are plotted in detail in the brightness graph.
And the raw values and times are in the data files.
