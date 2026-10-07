# CDC forwarding reference

These are connection handling and forwarding speed details
for the CDC.

(pre-start-scan)=
## Scanning for `pre_start`

The fake reads the CDC stream a line at a time,
with two prefix checks and no JSON parser,
relying on the line format the tester sends,
listed under [what the fake depends on](../01_overview/faq.md).
The rules, in the order the stream meets them:

-   A line ends at a newline.
    A trailing carriage return is ignored,
    and leading spaces are skipped before the prefix checks,
    as the tester indents each field.
-   A `"type": "pre_start"` line opens a `pre_start` document.
    Every other line outside one is ignored,
    including the `device_message_us` lines of the other document
    types, which is why the `type` line has to come first.
-   A `"device_message_us": ` line inside an open `pre_start` ends it.
    The digits after the prefix, up to the first non-digit, are the
    value, logged with the fake's clock as `test_pre_start`.
    No digits, or more than fit a 64-bit value,
    log `error_test_pre_start` instead.
    The `}` that follows is then outside any `pre_start` and ignored,
    the working case.
-   A `}` line inside an open `pre_start` ends it without a value,
    logged as `error_test_pre_start`.
-   A `"type": ` line of any kind inside an open `pre_start` ends it
    the same way, then opens a new one if it's a `pre_start`.
    That covers a document that lost its `}`.
-   A line longer than the line buffer is dropped whole,
    up to its newline, with no log of its own.
    If it was the value line, the `}` reports the loss.
    A dropped `type` line is a silently missed `pre_start`,
    which is acceptable for a document whose lines are all short.
-   A detach ends the stream and resets the scanner.
    A `pre_start` open at the detach is a cut-off one,
    logged as `error_test_pre_start`.

So each `pre_start` document logs exactly one line,
`test_pre_start` or `error_test_pre_start`,
and neither delays the CDC forwarding.

## CDC lifecycle

After each USB attach, the fake opens the tester's CDC interface and
asserts DTR.

-   Attach:
    -   Starts the [`CDC_CONNECT_TIMEOUT_MS`](build_parameters.md) timer.
-   Open attempt:
    -   If the interface accepts DTR:
        -   Stops the timer.
        -   Clears blue from the status LED.
        -   Logs a `cdc_connect` message.
    -   Otherwise, if the request stalls:
        -   Stops the timer.
        -   Sets the status LED to blue.
        -   Logs a `cdc_refused` message.
-   Timeout, if the timer expires before open:
    -   Sets the status LED to blue.
    -   Logs a `cdc_none` message.
-   Error in reading:
    -   Drops the interface.
    -   Logs a `cdc_loss_error` message.
    -   Sets the status LED to blue.
-   Detach:
    -   Stops the timer.
    -   Clears blue from the status LED.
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
