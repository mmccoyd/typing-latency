# Accuracy

The tester records latencies in milliseconds,
and we think it's around that accurate
for the individual AB transition latencies,
if the sensor position is stable.
The tester tracks the
[monitor's refresh](monitor_refresh.md)
so that the keypresses will evenly span the refresh interval,
but that tracking can fail.
When that happens,
the individual latencies are still as accurate,
but the distribution they present together
can be artificially clumpy
and may leave out the bottom or top of the latency range
of the monitor's refresh interval.

A reference "computer" system with controllable latency
is being built
as a second firmware
to validate the accuracy of the AB transition latency measurements,
but it's incomplete.

## Interim hand-waving

In the interim,
one graph detail helps address whether the tester's clock is accurate,
but it doesn't address whether the right thing is being measured and
done so accurately.

The USB queuing and acknowledgment graph with a
[100 Hz](../06_examples/index.md)
monitor refresh rate gives an indication of how well your board's clock
tracks with the computer's USB clock.
High-speed USB relies on having a very accurate clock,
so your computer's USB clock is likely more accurate than needed here.
The microcontroller clock not drifting from the USB clock
goes toward answering whether the milliseconds the tester is using
are real milliseconds.
You can create that graph with a 100 Hz refresh rate
even if that isn't your monitor's real refresh rate.

## Reference latency system (incomplete)

The **incomplete** reference latency system
is a separate microcontroller acting as a USB host with an LED.
The tester typing `#` turns the reference's LED on, and
typing backspace turns it off.
Its latency is configurable and should be accurate to
better than about 30 microseconds,
well below the tester's millisecond resolution.

It logs its created latency and
forwards the tester's observed latency to a real computer.
On the real computer,
those reports can be compared to assess the tester's accuracy.

A diagram of its operation is below.
For the details and the code, see its
[`tlt_fake_computer`][fake-computer] subfolder.

% Alt text copied from `tlt_fake_computer/docs/01_overview/fake_operation.md`;
% keep the two in sync.
```{pikchr} ../../tlt_fake_computer/docs/01_overview/fake_overview.pikchr
---
align: center
alt: >-
  The tester, upper left, plugs into the fake computer's host port.
  The fake's LED sits above the fake, next to the light sensor.
  Inside the fake, keypresses pass up through a fixed delay
  to a 10 ms LED update.
  Below, a Pi Debug Probe carries two streams to a real computer:
  the tester's CDC results, forwarded over UART,
  and the fake's own SWD log of when each press arrived
  and the latency it created.
  The real computer shows both logs side by side,
  linked by the test's start time.
---
```

[fake-computer]: https://github.com/mmccoyd/typing-latency/tree/main/tlt_fake_computer
