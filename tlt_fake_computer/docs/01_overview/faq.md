# Frequent questions

These are more details on various issues.

## Why does the CDC forward use UART

The CDC forward uses UART for simplicity.
The Pi Debug Probe presents the UART to the real computer
as a separate USB serial connection,
which is what the graph utility expects,
without extra work by added host utilities.

The fake's hardware USB connector is used for the USB host
for better host fidelity with the tester.

## What does the fake depend on

The fake relies on these from the tester:

-   Requests 1 ms HID polling.
-   Supports the HID boot protocol.
-   Follows the tlt_protocol for its CDC data.
-   Typed report body contains neither `#` nor backspace.
-   Tolerance of slow forwarding of the CDC channel.

The analysis depends on that:

-   The tester has a timely HID ack timestamp from a USB ISR.

## What doesn't the fake do

The fake can't simulate latencies beyond the first two LED refresh
intervals,
such as a 10 ms refresh interval with latencies ranging from 22 to 32 ms.
It requires the fixed processing delay to be at most the
refresh interval to simplify the update logic.

For a set of build parameters,
the fake only implements a simple linear latency change and wrap
matching input arrival time changes.

To create data usable for checking the tester's accuracy,
the fake is only designed for one character patterns,
specifically the `hash1` and `backspace1` patterns.
The fake itself neither knows nor cares what pattern
the tester might be typing.
But whether the results can help check the tester's accuracy does care.

### Things that are the analysis's job, not the fake's

-   Filtering out the pretest `A` and `B` brightness presses
    and the resetting `B` to `A` presses
    from the timed `A` to `B` presses.

## How does the fake differ from a real computer

The fake removes everything between the USB port and the pixels:
no operating system, editor, graphics card, or display panel.
In their place are a fixed processing delay and a fixed refresh cadence,
both fixed per build,
so the time from the fake receiving the key to the LED changing
is known in advance.

The typed report doesn't show on the fake's LED display;
the results reach the real computer over the CDC-to-UART forwarding.

The fake uses the USB HID boot protocol
to communicate with the keyboard (the tester)
while most real keyboards and computers
would use the more flexible report protocol.
The tester starts in the report protocol
before being switched to the boot protocol by the fake.
In most cases, the bytes sent under either protocol are the same;
the boot protocol is a simpler fixed way of defining those bytes.

