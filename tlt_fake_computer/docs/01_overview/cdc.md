# CDC forward and timestamp

The fake's second job is to
forward the USB CDC data from the tester
to the real computer, over UART and the Pi Debug Probe,
and log timestamps of the `pre_start` messages.

The CDC data follows the concatenated JSON protocol described
in the `tlt_protocol` project.

The CDC traffic is one way.
The tester only sends, and the real computer utilities only receive.

Neither the forwarding nor the `pre_start` timestamping
delays HID processing.

For connection handling and forwarding speed details,
see [CDC reference](../09_reference/cdc.md).

## Forward CDC

The fake forwards the data it gets.
If the tester goes away mid-message, the forwarded data ends there.

Each CDC packet is forwarded before requesting the next packet.
This ensures that the fake doesn't get a backlog of data.
The fake doesn't drop any CDC data that the tester tries to send.

The fake doesn't need to be up and connected to the tester
in time to see and forward
the tester's `board_boot` document.

## Extract `pre_start` time

The fake logs to SWD when a new test is indicated
by a JSON `pre_start` document.
That document may span packet boundaries.
The fake relies on the tester sending the `pre_start` document with
one line per field.
That format reduces a stream processing task to two simple line prefix checks.
The current tester firmware sends the document that way for readability,
but that isn't required by the protocol.

The value of the `device_message_us` field (the tester's clock time)
is copied out of the JSON `pre_start` document and
logged with the fake's clock time as a `test_pre_start` message.

Logging the clocks together
allows aligning tests between the
created latency SWD log stream and
the observed latency CDC JSON messages.
It doesn't factor into the actual latency calculations.

A few seconds off doesn't matter,
as tests take ten to twenty seconds and don't usually follow each other
immediately.

The fake takes the timestamp to log when it has the
`device_message_us` line,
which the tester sends last, stamped just before.
The log line is described in the
[SWD reference](../09_reference/swd_log.md).

A malformed `pre_start` or a cut-off one is logged
as an `error_test_pre_start` message.
The line rules and what counts as malformed are in the
[CDC reference](../09_reference/cdc.md).

Nothing about the `pre_start` handling delays the CDC forwarding,
beyond some simple copying to have the needed data.
