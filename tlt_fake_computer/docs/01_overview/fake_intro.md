# Introduction

<!-- vale Google.Quotes = NO -->

The fake computer provides the data
to check the tester's measurement accuracy,
but doesn't do the analysis.
It's a microcontroller with an LED and configurable typing latency
for the tester to measure.

In use,
the fake turns its LED on or off when the tester types a `#` or backspace,
and logs the created latency.
The tester measures the user latency it sees and reports it,
over USB CDC through the fake and a Pi Debug Probe,
to a real computer.
The real computer compares the fake's log of created latencies
to the tester's user latencies, accounting for the HID ack delay.
For a detailed walkthrough, see [Operation walkthrough](fake_operation.md).

The fake helps to measure the tester's accuracy because:

```text
tester's user latency ≈ HID ack delay + fake's created latency
```

Linking the HID keyboard input to the LED and documenting that latency
is the fake's core job. The fake:

-   Updates the LED for each newly present keypress of
    `#` or backspace; ignores key releases and other keypresses.
-   Adds a delay after the HID transfer completes,
    and then makes the LED change at the first available LED refresh tick.
-   Logs, over SWD and the Pi Debug Probe,
    the latency produced for each keypress,
    for comparison on the real computer with
    the latencies the tester reports.

The CDC input, with the tester's user latency results,
is forwarded to the real computer, over UART and a Pi Debug Probe.
At each `pre_start` message, the tester's and fake's
clocks are logged together, connecting the SWD created latency logs
with the CDC user latency reports.

The fake provides a fixed processing delay and a fixed LED refresh interval,
set at build, with the delay no more than the refresh interval.
It's only a crude simulation of a real computer system's latency.
The fake is designed for [single-key patterns only](faq.md).

The fake sends data to the real computer during the latency test,
instead of sending it all at the end of the test.
This matches the tester's pattern of only sending data between transitions
and shouldn't interfere with the timed `ab` transitions.

The data goes out:

-   After a transition, when the fake's job of changing the LED is over.
-   When the tester sends CDC data, which the current tester
    only does between transitions.
-   During fake startup or connection changes.

For the details, see
[HID to LED processing](hid.md),
[CDC forward and timestamp](cdc.md),
[SWD logging](../09_reference/swd_log.md),
and [Build](../03_build/index.md).

## Four different latencies

The fake creates a latency that it can measure and report,
with a *created latency* definition
that's close to the tester's *observed latency*.
But four different latencies exist between the tester and the fake.
In these fake computer documents,
created and observed latency have the meanings below.
They're first sketched visually, but not to scale,
with their timestamps `¦` or hardware times `|`:

```text
Tester User:      ¦ press USB queue stamp ...                  ... photon stamp ¦

Fake   Created:                     ¦ IN stamp ...       ... LED set stamp ¦
Fake   Hardware:                  | USB IN ...              ...  photon out |
Tester Observed:                    ¦ IN ack stamp ...         ... photon stamp ¦
```

Three latencies share roughly a common start time,
so they're good candidates for checking the tester's accuracy.

-   Created latency:
    -   Fake stamps the press arrival → stamps setting the LED pin voltage.
    -   What the firmware created in its timestamp-mediated view.
    -   These are times that the fake sees and so can plan and measure.
    -   If the pin is set by hardware at a known cycle plan,
        the stamp is the planned clock cycle.
-   Hardware latency:
    -   Fake USB gets the press → photon output reaches target level.
    -   These are the physical changes on the computer/fake,
        but measuring them is more involved.
-   Observed latency:
    -   Tester stamps the HID ack → stamps seeing the brightness change.
    -   This is the tester's reported latency minus the delay until the
        host HID polling interval retrieves the press and acknowledges it.

The fake's created latency log
helps in checking how well the tester's observed latency
reflects the real hardware latency.
As the three latencies have a shared start point,
differences in the latencies
mean the endpoints aren't measuring what's intended.

The tester reports a user-oriented latency
from roughly when the key was pressed,
and it includes the variable delay of the HID polling interval.

-   User latency:
    -   Tester stamps queuing the press → stamps seeing the brightness change.

This is what the user sees and is the system latency,
as the system includes the polling interval.
But it's less useful for assessing the tester's accuracy
than the observed, sans polling, latency.
