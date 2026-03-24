# Examples

Here are a few graph examples

## Sensor movement

The 


## Cleaner 100 Hz examples

Most laptop screens have a 60 Hz refresh interval as seen in the
[basic use](../04_use/basic) description.
But a 100 Hz refresh interval allows us to illustrate two things.

First, the shorter monitor refresh interval 
reduces the average latency contribution caused by the monitor to
5 ms from 8.4 ms.
As the band that most of the latencies fall in is narrower
at 10 ms, one second divided by 100, instead of 16.7 ms.

Second, 
the lower graph is less cluttered in how the press acknowledgments
show up.
That graph lays all of the monitor refresh intervals on top of each other
to show where the key press queuing and acknowledgments occur
relative to the monitor refresh interval.
With a 60 Hz monitor, the monitor refresh interval is 16.67 ms.
When we add into that a USB polling interval of 1 ms,
the USB polling occur three times in every millisecond of the overlaid
monitor refresh intervals.
With a 100 Hz monitor, the monitor refresh interval is 10.00 ms,
so we get only one USB polling event per millisecond of the overlaid graph.
This doesn't affect the results any,
but it makes a clearer graph for understanding the device queuing vs
computer acknowledging part of the typing process.

Also,
the test here used a microcontroller board that tends to have a more
stable clock frequency, as the board's components are not as tightly packed,
meaning the clock is less affected by nearby heat sources.
That means our planned queuing times, using the microcontroller clock,
do a better job of evenly spanning across the monitor's refresh interval.
This doesn't affect the results beyond giving a slightly more uniform
sampling, but we'll mostly use the larger more stable clocked 
microcontroller board in the examples as it makes understanding the graphs
for the first time easier.


## Noisy signal


## Raw serial port data

This the Linux console latency on a Raspberry Pi 3B with
`tio` used to capture the serial port data.
Thus no user nor host provided information was captured in the log.
The log file was then graphed on a less constrained machine.

