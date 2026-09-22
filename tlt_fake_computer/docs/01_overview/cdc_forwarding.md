# CDC forwarding from tester to real computer

The fake's second job is to
forward any USB CDC data from the tester
to the real computer, over UART and the Pi Debug Probe.

This data is the tester's results from
measuring the latency of the fake's LED brightness changes,
which need to reach the computer for analysis.
On the computer this forwarded data is retrieved by either
a serial port logger or the Typing Latency Tester graph utility.

Each CDC packet is forwarded before requesting the next packet.
This ensures that the fake doesn't get a backlog of data.

Forwarding never delays HID processing.

The fake doesn't drop any CDC data that the tester tries to send.

The UART baud rate is a build parameter,
with a default of 115200 baud, 
at which speed `ab` documents take ~140 ms.
