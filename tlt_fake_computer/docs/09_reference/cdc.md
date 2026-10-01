# CDC forwarding reference

These are connection handling and forwarding speed details
for the CDC.

## Test `pre_start` errors

Errors while extracting fields from the
`pre_start` document
log as an `error_test_pre_start` message to SWD,
but don't affect the CDC forwarding.

## CDC lifecycle

After each USB attach, the fake opens the tester's CDC interface and
asserts DTR.

-   Attach:
    -   Starts the [`CDC_CONNECT_TIMEOUT_MS`](build_parameters.md) timer.
-   Open attempt:
    -   If the interface accepts DTR:
        -   Stops the timer.
        -   Clears blue from the on-board LED.
        -   Logs a `cdc_connect` message.
    -   Otherwise, if the request stalls:
        -   Stops the timer.
        -   Sets the on-board LED to blue.
        -   Logs a `cdc_refused` message.
-   Timeout, if the timer expires before open:
    -   Sets the on-board LED to blue.
    -   Logs a `cdc_none` message.
-   Error in reading:
    -   Drops the interface.
    -   Logs a `cdc_loss_error` message.
    -   Sets the on-board LED to blue.
-   Detach:
    -   Stops the timer.
    -   Clears blue from the on-board LED.
    -   Logs a `cdc_loss` message, if the interface is open.

Waiting with nothing attached isn't an error,
and the tester's own attach, detach, and reattach at boot
restart the timer rather than setting blue.

Lack of a CDC interface doesn't stop HID-to-LED processing.

## Forwarding speed

The fake uses the standard UART 115,200 baud rate.
The current tester pauses much longer between `ab` transitions
than the transfer delay from that baud rate,
and doesn't do timed tests while it's doing CDC.
So the `ab` message delay of ~140 ms at 115,200 baud
doesn't lengthen how long it takes to run tests very much
and won't affect the tester results.
A 921,600 baud rate reduces it to about 18 ms,
saving about 4 seconds over a 30-transition test.
