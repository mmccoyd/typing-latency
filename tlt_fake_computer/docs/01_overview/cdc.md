# CDC forward and timestamp

The fake's second job is to
forward the USB CDC data from the tester
to the real computer, over UART and the Pi Debug Probe,
and log timestamps of the `pre_start` messages.

The CDC data follows the concatenated JSON protocol described
in the `tlt_protocol` project.

The CDC traffic is one way.
The tester only sends, and the real computer utilities only receive.

Neither the forwarding nor the `pre_start` time stamping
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
the tester's `board_boot`.

## Extract `pre_start` time

The fake logs to SWD when a new test is indicated by a `pre_start` message,
a message that will span packet boundaries.
The value of the "device_message_us" field (the tester's clock time)
is copied out of the `pre_start` message and
printed on a log line with the fake's clock time.

These paired timestamps are for matching tests with each other from the logs.
A few seconds off doesn't matter,
as tests take ten to twenty seconds and don't usually follow each other
immediately.

The fake takes the timestamp to log when it has the full message,
as the tester timestamps just before sending the final field.
The log line is described in the
[SWD reference](../09_reference/swd_log.md).

A malformed `pre_start` or a cutoff one is logged.

Nothing about the `pre_start` handling delays the CDC forwarding,
beyond some simple copying to have the needed data.
