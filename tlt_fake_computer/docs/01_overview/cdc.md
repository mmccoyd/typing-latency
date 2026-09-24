# CDC forwarding

The fake's second job is to
forward any USB CDC data from the tester
to the real computer, over UART and the Pi Debug Probe.

The CDC data is the tester's results from
measuring the latency of the fake's LED brightness changes,
which need to reach the real computer for analysis.
On the computer this forwarded data is retrieved by either
a serial port logger or the tester's graph utility.

Each CDC packet is forwarded before requesting the next packet.
This ensures that the fake doesn't get a backlog of data.

Forwarding never delays HID processing.

The fake doesn't drop any CDC data that the tester tries to send.

The UART baud rate is a build parameter,
with a default of 115200 baud, 
at which speed `ab` documents take ~140 ms.

## Messages

The CDC data follows the concatenated JSON protocol described
in the `tlt_protocol` project.

The fake doesn't need to be up and connected to the tester
in time to see and forward 
the `board_boot` message from the tester.

The CDC starting data is always provided by the tester.
But the CDC data after the `#` and backspace `A→B` transition
and the final CDC data
only occur if a sufficient brightness change is seen.
If the brightness doesn't change enough,
the tester types a report starting with
"Not enough brightness separation,"
and in that case the tester doesn't send the final CDC report.
