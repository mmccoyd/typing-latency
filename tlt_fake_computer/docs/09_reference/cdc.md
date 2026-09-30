# CDC forwarding reference

These are connection handling and forwarding speed details
for the CDC.

## CDC connection

After each USB attach, the fake opens the tester's CDC interface and
asserts DTR.

-   If the CDC interface isn't open within
    [`CDC_CONNECT_TIMEOUT_MS`](build_parameters.md)
    of an attach,
    the fake sets the on-board LED to blue
    and logs `event=error message="No CDC connection"`.
-   A detach clears the wait timer, and the next attach starts it again,
    so the tester's own attach, detach, reattach at boot
    doesn't set blue.
    -   Blue clears when the CDC interface opens.
    -   With nothing attached, the fake just waits; that isn't an error.

Lack of a CDC interface doesn't stop HID to LED processing.

## Forwarding speed

The fake uses the standard, a bit legacy,
UART speed of 115,200 baud.
The current tester pauses much longer between `ab` transitions
than the transfer delay from that baud rate,
and doesn't do timed tests while it's doing CDC.
So the `ab` message delay of ~140 ms at 115,200 baud
doesn't lengthen how long it takes to run tests very much
and won't affect the tester results.
A 921,600 baud rate reduces it to about 18 ms,
saving about 4 seconds over a 30 transition test.

